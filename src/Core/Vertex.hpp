#pragma once
// -----------------------------------------------------------------------------
// CPU-side geometry. Pure data with no graphics API: loaders and shape builders
// fill it, Rendering uploads it and describes its layout (see VertexLayout.hpp).
// -----------------------------------------------------------------------------
#include "Math.hpp"

#include <cstdint>
#include <vector>

// A single vertex: position, per-vertex color and texture coordinate.
struct Vertex {
    vmath::vec3 pos;
    vmath::vec3 color;
    vmath::vec2 uv;
};

// CPU-side geometry produced by a builder or a loader.
struct MeshData {
    std::vector<Vertex>   vertices;
    std::vector<uint32_t> indices;
};
