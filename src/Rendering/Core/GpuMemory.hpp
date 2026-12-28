#pragma once
// -----------------------------------------------------------------------------
// Buffers and images together with their memory, which comes from the Vulkan
// Memory Allocator (VMA). Created and destroyed through VulkanDevice.
// -----------------------------------------------------------------------------
#include <vulkan/vulkan.h>

// Declared here so that only the .cpp files using VMA include its large header.
VK_DEFINE_HANDLE(VmaAllocator)
VK_DEFINE_HANDLE(VmaAllocation)

enum class BufferMemory {
    DeviceLocal, // GPU only; filled by a copy from a staging buffer
    HostWritable // stays mapped; write it in order and never read it back
};

struct GpuBuffer {
    VkBuffer      handle     = VK_NULL_HANDLE;
    VmaAllocation allocation = VK_NULL_HANDLE;
    void*         mapped     = nullptr; // HostWritable only
};

struct GpuImage {
    VkImage       handle     = VK_NULL_HANDLE;
    VmaAllocation allocation = VK_NULL_HANDLE;
};
