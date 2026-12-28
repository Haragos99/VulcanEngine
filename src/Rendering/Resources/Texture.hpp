#pragma once
// -----------------------------------------------------------------------------
// Texture: a self-contained GPU texture resource (image + memory + view +
// sampler) and its descriptor set. Mirrors the DirectXEngine Texture class:
// scene objects own a Texture and bind it when they draw.
// -----------------------------------------------------------------------------
#include "GpuMemory.hpp"

#include <cstdint>
#include <string>

class VulkanDevice;

class Texture {
public:
    // Borrows the device, which must outlive the texture.
    // `name` labels its resources in validation messages and RenderDoc.
    Texture(const VulkanDevice& device, std::string name);
    ~Texture();

    Texture(const Texture&)            = delete;
    Texture& operator=(const Texture&) = delete;

    // Procedural 8x8 grey checkerboard (the engine's default texture).
    void createCheckerboard();
    // Solid 1x1 color texture (mirrors DirectXEngine CreateSolidColorTexture).
    void createSolidColor(float r, float g, float b, float a);

    // Allocate and write the combined-image-sampler descriptor set from a pool.
    void allocateDescriptor(VkDescriptorPool pool, VkDescriptorSetLayout layout);
    // Bind this texture's descriptor set at the given set index.
    void bind(VkCommandBuffer cmd, VkPipelineLayout pipelineLayout, uint32_t setIndex) const;

    VkDescriptorSet descriptorSet() const { return set_; }

private:
    void createFromPixels(const void* pixels, uint32_t w, uint32_t h);
    void createSampler();
    VkCommandBuffer beginSingleTime() const;
    void            endSingleTime(VkCommandBuffer cmd) const;

    const VulkanDevice& device_;
    std::string         name_;

    GpuImage        image_;
    VkImageView     view_    = VK_NULL_HANDLE;
    VkSampler       sampler_ = VK_NULL_HANDLE;
    VkDescriptorSet set_     = VK_NULL_HANDLE; // freed with the owning pool
};
