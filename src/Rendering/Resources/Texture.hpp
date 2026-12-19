#pragma once
// -----------------------------------------------------------------------------
// Texture: a self-contained GPU texture resource (image + memory + view +
// sampler) and its descriptor set. Mirrors the DirectXEngine Texture class:
// scene objects own a Texture and bind it when they draw.
// -----------------------------------------------------------------------------
#include <vulkan/vulkan.h>
#include <cstdint>
#include <string>

class Texture {
public:
    // Borrows the device handles needed to build and free GPU resources.
    // `name` labels them in validation messages and RenderDoc.
    Texture(VkDevice device, VkPhysicalDevice physical, VkCommandPool pool, VkQueue queue,
            std::string name);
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
    void     createFromPixels(const void* pixels, uint32_t w, uint32_t h);
    void     createSampler();
    uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags props) const;
    VkCommandBuffer beginSingleTime() const;
    void            endSingleTime(VkCommandBuffer cmd) const;

    VkDevice         device_   = VK_NULL_HANDLE;
    VkPhysicalDevice physical_ = VK_NULL_HANDLE;
    VkCommandPool    pool_     = VK_NULL_HANDLE;
    VkQueue          queue_    = VK_NULL_HANDLE;

    std::string name_;

    VkImage        image_   = VK_NULL_HANDLE;
    VkDeviceMemory memory_  = VK_NULL_HANDLE;
    VkImageView    view_    = VK_NULL_HANDLE;
    VkSampler      sampler_ = VK_NULL_HANDLE;
    VkDescriptorSet set_    = VK_NULL_HANDLE; // freed with the owning pool
};
