#pragma once
// -----------------------------------------------------------------------------
// Texture: a self-contained GPU texture resource (image + memory + view +
// sampler) and its descriptor set. Mirrors the DirectXEngine Texture class:
// scene objects own a Texture and bind it when they draw.
// -----------------------------------------------------------------------------
#include "DescriptorAllocator.hpp"
#include "GpuMemory.hpp"

#include <cstdint>
#include <string>

class DeletionQueue;
class UploadContext;
class VulkanDevice;

class Texture {
public:
    // Borrows the device and the queue, which must outlive the texture.
    // `name` labels its resources in validation messages and RenderDoc.
    Texture(const VulkanDevice& device, DeletionQueue& deletionQueue, std::string name);
    ~Texture(); // frees the image once no frame in flight uses it

    Texture(const Texture&)            = delete;
    Texture& operator=(const Texture&) = delete;

    // The pixels are copied at the start of the next frame.
    // Procedural 8x8 grey checkerboard (the engine's default texture).
    void createCheckerboard(UploadContext& uploads);
    // Solid 1x1 color texture (mirrors DirectXEngine CreateSolidColorTexture).
    void createSolidColor(UploadContext& uploads, float r, float g, float b, float a);

    // Allocates and writes the combined-image-sampler descriptor set. The allocator
    // must outlive the deletion queue, which gives the set back.
    void allocateDescriptor(DescriptorAllocator& descriptors, VkDescriptorSetLayout layout);
    // Bind this texture's descriptor set at the given set index.
    void bind(VkCommandBuffer cmd, VkPipelineLayout pipelineLayout, uint32_t setIndex) const;

    VkDescriptorSet descriptorSet() const { return set_.handle; }

private:
    void createFromPixels(UploadContext& uploads, const void* pixels, uint32_t w, uint32_t h);
    void createSampler();

    const VulkanDevice& device_;
    DeletionQueue&      deletionQueue_;
    std::string         name_;

    GpuImage             image_;
    VkImageView          view_        = VK_NULL_HANDLE;
    VkSampler            sampler_     = VK_NULL_HANDLE;
    DescriptorAllocator* descriptors_ = nullptr; // where set_ came from
    DescriptorSet        set_;
};
