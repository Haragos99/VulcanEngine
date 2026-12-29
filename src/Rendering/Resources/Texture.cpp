#include "Texture.hpp"
#include "DebugUtils.hpp"
#include "DeletionQueue.hpp"
#include "Sync.hpp"
#include "VulkanDevice.hpp"
#include "VulkanUtils.hpp"

#include <array>
#include <cstring>
#include <utility>
#include <vector>

using namespace vkutil;

Texture::Texture(const VulkanDevice& device, DeletionQueue& deletionQueue, std::string name)
    : device_(device), deletionQueue_(deletionQueue), name_(std::move(name)) {}

Texture::~Texture() {
    if (!image_.handle) return;
    deletionQueue_.push([&device = device_, sampler = sampler_, view = view_,
                         image = image_]() mutable {
        vkDestroySampler(device.handle(), sampler, nullptr);
        vkDestroyImageView(device.handle(), view, nullptr);
        device.destroyImage(image);
    });
}

void Texture::createCheckerboard() {
    const uint32_t w = 8, h = 8;
    std::array<uint8_t, w * h * 4> pixels{};
    for (uint32_t y = 0; y < h; ++y) {
        for (uint32_t x = 0; x < w; ++x) {
            bool even = ((x + y) & 1) == 0;
            uint8_t v = even ? 255 : 200;
            size_t i = (y * w + x) * 4;
            pixels[i + 0] = v;
            pixels[i + 1] = v;
            pixels[i + 2] = v;
            pixels[i + 3] = 255;
        }
    }
    createFromPixels(pixels.data(), w, h);
    createSampler();
}

void Texture::createSolidColor(float r, float g, float b, float a) {
    uint8_t px[4] = {
        static_cast<uint8_t>(r * 255.0f),
        static_cast<uint8_t>(g * 255.0f),
        static_cast<uint8_t>(b * 255.0f),
        static_cast<uint8_t>(a * 255.0f),
    };
    createFromPixels(px, 1, 1);
    createSampler();
}

VkCommandBuffer Texture::beginSingleTime() const {
    VkCommandBufferAllocateInfo ai{};
    ai.sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    ai.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ai.commandPool        = device_.commandPool();
    ai.commandBufferCount = 1;
    VkCommandBuffer cmd;
    vkAllocateCommandBuffers(device_.handle(), &ai, &cmd);
    VkCommandBufferBeginInfo bi{};
    bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cmd, &bi);
    return cmd;
}

void Texture::endSingleTime(VkCommandBuffer cmd) const {
    vkEndCommandBuffer(cmd);
    vksync::submit(device_.graphicsQueue(), cmd);
    vkQueueWaitIdle(device_.graphicsQueue());
    vkFreeCommandBuffers(device_.handle(), device_.commandPool(), 1, &cmd);
}

void Texture::createFromPixels(const void* pixels, uint32_t w, uint32_t h) {
    VkDeviceSize imageSize = static_cast<VkDeviceSize>(w) * h * 4;

    GpuBuffer staging = device_.createBuffer(imageSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                                             BufferMemory::HostWritable, name_ + " staging");
    std::memcpy(staging.mapped, pixels, static_cast<size_t>(imageSize));

    image_ = device_.createImage(w, h, VK_FORMAT_R8G8B8A8_SRGB,
                                 VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                                 name_);

    // UNDEFINED -> TRANSFER_DST, copy, TRANSFER_DST -> SHADER_READ_ONLY.
    VkCommandBuffer cmd = beginSingleTime();
    VkImageMemoryBarrier2 barrier = vksync::imageBarrier(image_.handle, VK_IMAGE_ASPECT_COLOR_BIT);
    barrier.oldLayout     = VK_IMAGE_LAYOUT_UNDEFINED;
    barrier.newLayout     = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    barrier.srcStageMask  = VK_PIPELINE_STAGE_2_NONE; // new image, nothing to wait for
    barrier.srcAccessMask = VK_ACCESS_2_NONE;
    barrier.dstStageMask  = VK_PIPELINE_STAGE_2_COPY_BIT;
    barrier.dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
    vksync::recordBarriers(cmd, &barrier, 1);

    VkBufferImageCopy region{};
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.layerCount = 1;
    region.imageExtent                 = {w, h, 1};
    vkCmdCopyBufferToImage(cmd, staging.handle, image_.handle, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

    barrier.oldLayout     = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    barrier.newLayout     = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    barrier.srcStageMask  = VK_PIPELINE_STAGE_2_COPY_BIT;
    barrier.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
    barrier.dstStageMask  = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
    barrier.dstAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
    vksync::recordBarriers(cmd, &barrier, 1);
    endSingleTime(cmd);

    device_.destroyBuffer(staging);

    view_ = device_.createImageView(image_.handle, VK_FORMAT_R8G8B8A8_SRGB,
                                    VK_IMAGE_ASPECT_COLOR_BIT, name_ + " view");
}

void Texture::createSampler() {
    VkSamplerCreateInfo si{};
    si.sType        = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    si.magFilter    = VK_FILTER_NEAREST;
    si.minFilter    = VK_FILTER_NEAREST;
    si.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    si.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    si.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    si.borderColor  = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
    si.mipmapMode   = VK_SAMPLER_MIPMAP_MODE_NEAREST;
    check(vkCreateSampler(device_.handle(), &si, nullptr, &sampler_), "Texture sampler");
    vkdebug::setName(device_.handle(), sampler_, name_ + " sampler");
}

void Texture::allocateDescriptor(VkDescriptorPool pool, VkDescriptorSetLayout layout) {
    VkDescriptorSetAllocateInfo ai{};
    ai.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    ai.descriptorPool     = pool;
    ai.descriptorSetCount = 1;
    ai.pSetLayouts        = &layout;
    check(vkAllocateDescriptorSets(device_.handle(), &ai, &set_), "Texture descriptor set");
    vkdebug::setName(device_.handle(), set_, name_ + " set");

    VkDescriptorImageInfo imgInfo{};
    imgInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    imgInfo.imageView   = view_;
    imgInfo.sampler     = sampler_;

    VkWriteDescriptorSet w{};
    w.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    w.dstSet          = set_;
    w.dstBinding      = 0;
    w.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    w.descriptorCount = 1;
    w.pImageInfo      = &imgInfo;
    vkUpdateDescriptorSets(device_.handle(), 1, &w, 0, nullptr);
}

void Texture::bind(VkCommandBuffer cmd, VkPipelineLayout pipelineLayout, uint32_t setIndex) const {
    if (set_ == VK_NULL_HANDLE) return;
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout,
                            setIndex, 1, &set_, 0, nullptr);
}
