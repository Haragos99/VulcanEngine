#include "UploadContext.hpp"
#include "DebugUtils.hpp"
#include "DeletionQueue.hpp"
#include "Sync.hpp"
#include "VulkanDevice.hpp"

#include <cstring>

UploadContext::UploadContext(const VulkanDevice& device, DeletionQueue& deletionQueue)
    : device_(device), deletionQueue_(deletionQueue) {}

UploadContext::~UploadContext() {
    // Copies that were never recorded: the GPU has not seen these buffers.
    for (BufferCopy& c : buffers_) device_.destroyBuffer(c.staging);
    for (ImageCopy& c : images_)   device_.destroyBuffer(c.staging);
}

GpuBuffer UploadContext::createStaging(const void* data, VkDeviceSize size,
                                       const std::string& name) const {
    const GpuBuffer staging = device_.createBuffer(size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                                                   BufferMemory::HostWritable, name + " staging");
    std::memcpy(staging.mapped, data, static_cast<size_t>(size));
    return staging;
}

void UploadContext::releaseStaging(const GpuBuffer& staging) {
    deletionQueue_.push([&device = device_, buffer = staging]() mutable {
        device.destroyBuffer(buffer);
    });
}

void UploadContext::uploadBuffer(const GpuBuffer& target, const void* data, VkDeviceSize size,
                                 const std::string& name) {
    buffers_.push_back({createStaging(data, size, name), target.handle, size});
}

void UploadContext::uploadImage(const GpuImage& target, uint32_t width, uint32_t height,
                                const void* data, VkDeviceSize size, const std::string& name) {
    images_.push_back({createStaging(data, size, name), target.handle, {width, height, 1}});
}

void UploadContext::record(VkCommandBuffer cmd) {
    if (buffers_.empty() && images_.empty()) return;
    const vkdebug::ScopedLabel label(cmd, "Uploads");

    std::vector<VkImageMemoryBarrier2> barriers;
    barriers.reserve(images_.size());
    for (const ImageCopy& c : images_) {
        VkImageMemoryBarrier2 b = vksync::imageBarrier(c.target, VK_IMAGE_ASPECT_COLOR_BIT);
        b.oldLayout     = VK_IMAGE_LAYOUT_UNDEFINED;
        b.newLayout     = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        b.srcStageMask  = VK_PIPELINE_STAGE_2_NONE; // new image, nothing to wait for
        b.srcAccessMask = VK_ACCESS_2_NONE;
        b.dstStageMask  = VK_PIPELINE_STAGE_2_COPY_BIT;
        b.dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        barriers.push_back(b);
    }
    if (!barriers.empty())
        vksync::recordBarriers(cmd, barriers.data(), static_cast<uint32_t>(barriers.size()));

    // The targets are all different, so the copies need no barriers in between.
    for (const BufferCopy& c : buffers_) {
        VkBufferCopy region{};
        region.size = c.size;
        vkCmdCopyBuffer(cmd, c.staging.handle, c.target, 1, &region);
        releaseStaging(c.staging);
    }
    for (const ImageCopy& c : images_) {
        VkBufferImageCopy region{};
        region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        region.imageSubresource.layerCount = 1;
        region.imageExtent                 = c.extent;
        vkCmdCopyBufferToImage(cmd, c.staging.handle, c.target,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
        releaseStaging(c.staging);
    }

    // One barrier for all buffers, whatever they are used for (vertices, indices,
    // storage). Being this broad is fine once, at the start of a frame.
    if (!buffers_.empty())
        vksync::recordMemoryBarrier(cmd,
            VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
            VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
            VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT);

    for (VkImageMemoryBarrier2& b : barriers) {
        b.oldLayout     = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        b.newLayout     = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        b.srcStageMask  = VK_PIPELINE_STAGE_2_COPY_BIT;
        b.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        b.dstStageMask  = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT |
                          VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        b.dstAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
    }
    if (!barriers.empty())
        vksync::recordBarriers(cmd, barriers.data(), static_cast<uint32_t>(barriers.size()));

    buffers_.clear();
    images_.clear();
}
