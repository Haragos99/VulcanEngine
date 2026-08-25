#pragma once
// -----------------------------------------------------------------------------
// ScenePipelineLayout: the pipeline layout every scene pipeline shares - camera
// set 0, texture set 1 and the per-object push constants. Keeping it in one
// place is what lets Shaders be swapped per object without touching Renderer.
// -----------------------------------------------------------------------------
#include "VulkanDevice.hpp"

class ScenePipelineLayout {
public:
    ScenePipelineLayout(const VulkanDevice& device,
                        VkDescriptorSetLayout cameraSetLayout,
                        VkDescriptorSetLayout textureSetLayout);
    ~ScenePipelineLayout();

    ScenePipelineLayout(const ScenePipelineLayout&)            = delete;
    ScenePipelineLayout& operator=(const ScenePipelineLayout&) = delete;

    VkPipelineLayout handle() const { return layout_; }

private:
    const VulkanDevice& device_;
    VkPipelineLayout    layout_ = VK_NULL_HANDLE;
};
