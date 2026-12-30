#include "Texture.hpp"
#include "DebugUtils.hpp"
#include "DeletionQueue.hpp"
#include "UploadContext.hpp"
#include "VulkanDevice.hpp"
#include "VulkanUtils.hpp"

#include <array>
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

void Texture::createCheckerboard(UploadContext& uploads) {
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
    createFromPixels(uploads, pixels.data(), w, h);
    createSampler();
}

void Texture::createSolidColor(UploadContext& uploads, float r, float g, float b, float a) {
    uint8_t px[4] = {
        static_cast<uint8_t>(r * 255.0f),
        static_cast<uint8_t>(g * 255.0f),
        static_cast<uint8_t>(b * 255.0f),
        static_cast<uint8_t>(a * 255.0f),
    };
    createFromPixels(uploads, px, 1, 1);
    createSampler();
}

void Texture::createFromPixels(UploadContext& uploads, const void* pixels, uint32_t w,
                               uint32_t h) {
    const VkDeviceSize imageSize = static_cast<VkDeviceSize>(w) * h * 4;

    image_ = device_.createImage(w, h, VK_FORMAT_R8G8B8A8_SRGB,
                                 VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                                 name_);

    uploads.uploadImage(image_, w, h, pixels, imageSize, name_);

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
