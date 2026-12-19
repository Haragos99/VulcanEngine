#pragma once
// -----------------------------------------------------------------------------
// VertexLayout: tells a Vulkan pipeline how to read a Vertex. Kept apart from
// Vertex so geometry code does not depend on Vulkan.
// -----------------------------------------------------------------------------
#include "Vertex.hpp"

#include <array>
#include <cstddef>
#include <vulkan/vulkan.h>

namespace VertexLayout {

inline VkVertexInputBindingDescription bindingDescription() {
    VkVertexInputBindingDescription b{};
    b.binding   = 0;
    b.stride    = sizeof(Vertex);
    b.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
    return b;
}

// Locations match the `in` variables of shader.vert, mesh.vert and skybox.vert.
inline std::array<VkVertexInputAttributeDescription, 3> attributeDescriptions() {
    std::array<VkVertexInputAttributeDescription, 3> a{};
    a[0].location = 0; a[0].binding = 0; a[0].format = VK_FORMAT_R32G32B32_SFLOAT; a[0].offset = offsetof(Vertex, pos);
    a[1].location = 1; a[1].binding = 0; a[1].format = VK_FORMAT_R32G32B32_SFLOAT; a[1].offset = offsetof(Vertex, color);
    a[2].location = 2; a[2].binding = 0; a[2].format = VK_FORMAT_R32G32_SFLOAT;    a[2].offset = offsetof(Vertex, uv);
    return a;
}

} // namespace VertexLayout
