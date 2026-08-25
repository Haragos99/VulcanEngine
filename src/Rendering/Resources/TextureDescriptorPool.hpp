#pragma once
// -----------------------------------------------------------------------------
// TextureDescriptorPool: owns descriptor set 1 (a combined image sampler) - its
// layout and the pool textures allocate their sets from.
// -----------------------------------------------------------------------------
#include "VulkanDevice.hpp"

class TextureDescriptorPool {
public:
    explicit TextureDescriptorPool(const VulkanDevice& device, uint32_t maxTextures = 64);
    ~TextureDescriptorPool();

    TextureDescriptorPool(const TextureDescriptorPool&)            = delete;
    TextureDescriptorPool& operator=(const TextureDescriptorPool&) = delete;

    VkDescriptorSetLayout layout() const { return layout_; }
    VkDescriptorPool      pool()   const { return pool_; }

private:
    const VulkanDevice&   device_;
    VkDescriptorSetLayout layout_ = VK_NULL_HANDLE;
    VkDescriptorPool      pool_   = VK_NULL_HANDLE;
};
