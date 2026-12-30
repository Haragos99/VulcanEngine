#pragma once
// -----------------------------------------------------------------------------
// PipelineDesc: everything that differs between the engine's graphics pipelines.
// A pass sets only the fields it cares about. The defaults describe an opaque,
// depth-tested triangle list. Viewport and scissor are always dynamic, so a
// resize never rebuilds a pipeline.
// -----------------------------------------------------------------------------
#include "RenderTargetFormats.hpp"

#include <string>
#include <vector>
#include <vulkan/vulkan.h>

enum class BlendMode {
    Opaque,             // overwrite the target
    Alpha,              // color * a + target * (1 - a)
    PremultipliedAlpha, // color     + target * (1 - a); color already contains a
};

// How the vertex shader's inputs are read from buffers. Empty means no vertex
// buffer: the shader builds its positions from gl_VertexIndex.
struct VertexInput {
    std::vector<VkVertexInputBindingDescription>   bindings;
    std::vector<VkVertexInputAttributeDescription> attributes;
};

struct PipelineDesc {
    std::string name;           // shown in RenderDoc and validation messages
    std::string vertexShader;   // SPIR-V file names, e.g. "mesh.vert.spv"
    std::string fragmentShader;

    VkPipelineLayout    layout = VK_NULL_HANDLE;
    RenderTargetFormats formats;
    VertexInput         vertexInput;

    VkPrimitiveTopology topology     = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPolygonMode       polygonMode  = VK_POLYGON_MODE_FILL;
    VkCullModeFlags     cullMode     = VK_CULL_MODE_NONE;
    bool                depthTest    = true;
    bool                depthWrite   = true; // only has an effect with depthTest on
    VkCompareOp         depthCompare = VK_COMPARE_OP_LESS;
    BlendMode           blend        = BlendMode::Opaque;
};

// Builds the pipeline; the caller destroys it. Throws if a shader file is
// missing or the driver refuses the pipeline.
VkPipeline createGraphicsPipeline(VkDevice device, const PipelineDesc& desc);
