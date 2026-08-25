#pragma once
// -----------------------------------------------------------------------------
// SceneObjectRenderer: records the draw calls for the scene objects, honouring
// the current RenderMode and highlighting the selection. It owns no Vulkan
// resources - each object brings its own shader, texture and mesh.
// -----------------------------------------------------------------------------
#include "RenderTypes.hpp"

#include <vulkan/vulkan.h>

class Scene;

class SceneObjectRenderer {
public:
    explicit SceneObjectRenderer(VkPipelineLayout pipelineLayout);

    // Camera descriptor set 0 must already be bound.
    void record(VkCommandBuffer cmd, const Scene& scene, RenderMode mode) const;

private:
    void drawAll(VkCommandBuffer cmd, const Scene& scene, bool wireframe) const;
    void drawSelectionHighlight(VkCommandBuffer cmd, const Scene& scene) const;

    VkPipelineLayout pipelineLayout_ = VK_NULL_HANDLE;
};
