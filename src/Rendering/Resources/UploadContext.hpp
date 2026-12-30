#pragma once
// -----------------------------------------------------------------------------
// UploadContext: collects copies from CPU memory into new GPU resources and
// records them together at the start of the next frame. The frame's own submit
// and fence cover them, so uploading never waits for the GPU.
// -----------------------------------------------------------------------------
#include "GpuMemory.hpp"

#include <cstdint>
#include <string>
#include <vector>

class DeletionQueue;
class VulkanDevice;

class UploadContext {
public:
    UploadContext(const VulkanDevice& device, DeletionQueue& deletionQueue);
    ~UploadContext();

    UploadContext(const UploadContext&)            = delete;
    UploadContext& operator=(const UploadContext&) = delete;

    // Both copy `data` right away, so the caller may free it. The target needs
    // TRANSFER_DST usage and must be new: these copies do not wait for earlier
    // frames, which could still be reading an older resource. It can be drawn
    // with from the next recorded frame on.
    void uploadBuffer(const GpuBuffer& target, const void* data, VkDeviceSize size,
                      const std::string& name);
    // One tightly packed color mip; leaves the image in SHADER_READ_ONLY_OPTIMAL.
    void uploadImage(const GpuImage& target, uint32_t width, uint32_t height, const void* data,
                     VkDeviceSize size, const std::string& name);

    // Records everything collected so far. Call before rendering begins.
    void record(VkCommandBuffer cmd);

private:
    struct BufferCopy {
        GpuBuffer    staging;
        VkBuffer     target;
        VkDeviceSize size;
    };
    struct ImageCopy {
        GpuBuffer  staging;
        VkImage    target;
        VkExtent3D extent;
    };

    GpuBuffer createStaging(const void* data, VkDeviceSize size, const std::string& name) const;
    void      releaseStaging(const GpuBuffer& staging);

    const VulkanDevice&     device_;
    DeletionQueue&          deletionQueue_;
    std::vector<BufferCopy> buffers_;
    std::vector<ImageCopy>  images_;
};
