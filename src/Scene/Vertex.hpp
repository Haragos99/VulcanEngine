#pragma once
#include "Math.hpp"
#include <vulkan/vulkan.h>
#include <vector>
#include <array>
#include <cstdint>
#include <string>

// A single vertex: position, per-vertex color and texture coordinate.
struct Vertex {
    vmath::vec3 pos;
    vmath::vec3 color;
    vmath::vec2 uv;

    static VkVertexInputBindingDescription bindingDescription() {
        VkVertexInputBindingDescription b{};
        b.binding   = 0;
        b.stride    = sizeof(Vertex);
        b.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
        return b;
    }

    static std::array<VkVertexInputAttributeDescription, 3> attributeDescriptions() {
        std::array<VkVertexInputAttributeDescription, 3> a{};
        a[0].location = 0; a[0].binding = 0; a[0].format = VK_FORMAT_R32G32B32_SFLOAT; a[0].offset = offsetof(Vertex, pos);
        a[1].location = 1; a[1].binding = 0; a[1].format = VK_FORMAT_R32G32B32_SFLOAT; a[1].offset = offsetof(Vertex, color);
        a[2].location = 2; a[2].binding = 0; a[2].format = VK_FORMAT_R32G32_SFLOAT;    a[2].offset = offsetof(Vertex, uv);
        return a;
    }
};

struct MeshData {
    std::vector<Vertex>   vertices;
    std::vector<uint32_t> indices;
};

// GPU-resident mesh: vertex + index buffer pair. Uploaded via RenderContext and
// owned by the SceneObject that created it.
struct Mesh {
    VkBuffer       vertexBuffer = VK_NULL_HANDLE;
    VkDeviceMemory vertexMemory = VK_NULL_HANDLE;
    VkBuffer       indexBuffer  = VK_NULL_HANDLE;
    VkDeviceMemory indexMemory  = VK_NULL_HANDLE;
    uint32_t       indexCount   = 0;
};

namespace geometry {
    MeshData createCube();                                        // unit cube centered at origin (-0.5 .. 0.5)
    MeshData createPlane(float size);                             // XZ plane at y = 0, centered
    MeshData createSphere(uint32_t segments = 32, uint32_t rings = 16); // unit sphere, radius 0.5
    MeshData loadOBJ(const std::string& path);                   // Wavefront .obj (positions + uv)
}
