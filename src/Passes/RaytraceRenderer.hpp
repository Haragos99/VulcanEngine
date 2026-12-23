#pragma once
// -----------------------------------------------------------------------------
// RaytraceRenderer: the fullscreen analytic raytracer used by
// RenderMode::Raytrace. It owns its own descriptor layout, pool, uniform
// buffers and pipeline - completely separate from the rasterized scene path.
// -----------------------------------------------------------------------------
#include "RenderTargetFormats.hpp"
#include "RenderTypes.hpp"
#include "VulkanDevice.hpp"

#include <vector>

class Scene;

class RaytraceRenderer {
public:
    RaytraceRenderer(const VulkanDevice& device, const RenderTargetFormats& formats);
    ~RaytraceRenderer();

    RaytraceRenderer(const RaytraceRenderer&)            = delete;
    RaytraceRenderer& operator=(const RaytraceRenderer&) = delete;

    // Collects the scene's analytic shapes into this frame's uniform buffer.
    void update(uint32_t frame, const vmath::mat4& invViewProj, const vmath::vec3& cameraPos,
                const Scene& scene);
    void record(VkCommandBuffer cmd, uint32_t frame) const;

private:
    void createDescriptors();
    void createPipeline(const RenderTargetFormats& formats);

    const VulkanDevice& device_;

    VkDescriptorSetLayout        setLayout_      = VK_NULL_HANDLE;
    VkPipelineLayout             pipelineLayout_ = VK_NULL_HANDLE;
    VkPipeline                   pipeline_       = VK_NULL_HANDLE;
    VkDescriptorPool             pool_           = VK_NULL_HANDLE;
    std::vector<VkDescriptorSet> sets_;
    std::vector<VkBuffer>        buffers_;
    std::vector<VkDeviceMemory>  memory_;
    std::vector<void*>           mapped_;
};
