#pragma once
// -----------------------------------------------------------------------------
// VertexLayout: tells a Vulkan pipeline how to read a Vertex. Kept apart from
// Vertex so geometry code does not depend on Vulkan.
// -----------------------------------------------------------------------------
#include "PipelineDesc.hpp"
#include "Vertex.hpp"

#include <cstddef>
#include <vulkan/vulkan.h>

namespace VertexLayout {

// Locations match the `in` variables of shader.vert, mesh.vert and skybox.vert.
inline VertexInput vertexInput() {
    VertexInput input;
    input.bindings = {{0, sizeof(Vertex), VK_VERTEX_INPUT_RATE_VERTEX}};
    // location, binding, format, offset
    input.attributes = {
        {0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, pos)},
        {1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, color)},
        {2, 0, VK_FORMAT_R32G32_SFLOAT,    offsetof(Vertex, uv)},
    };
    return input;
}

} // namespace VertexLayout
