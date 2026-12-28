#pragma once
// -----------------------------------------------------------------------------
// Mesh: a GPU-resident vertex + index buffer pair. Created and freed through
// RenderContext; owned by whoever asked for it.
// -----------------------------------------------------------------------------
#include "GpuMemory.hpp"

#include <cstdint>

struct Mesh {
    GpuBuffer vertexBuffer;
    GpuBuffer indexBuffer;
    uint32_t  indexCount = 0;
};
