#pragma once
// -----------------------------------------------------------------------------
// Mesh: a GPU-resident vertex + index buffer pair. Created and freed through
// RenderContext; owned by whoever asked for it.
// -----------------------------------------------------------------------------
#include <cstdint>
#include <vulkan/vulkan.h>

struct Mesh {
    VkBuffer       vertexBuffer = VK_NULL_HANDLE;
    VkDeviceMemory vertexMemory = VK_NULL_HANDLE;
    VkBuffer       indexBuffer  = VK_NULL_HANDLE;
    VkDeviceMemory indexMemory  = VK_NULL_HANDLE;
    uint32_t       indexCount   = 0;
};
