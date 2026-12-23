#pragma once
// -----------------------------------------------------------------------------
// SkyboxRenderer: the environment cube drawn behind everything else. Owns its
// pipeline and its mesh; nothing else in the engine knows the sky exists.
// -----------------------------------------------------------------------------
#include "RenderContext.hpp"
#include "VulkanDevice.hpp"

class SkyboxRenderer {
public:
    SkyboxRenderer(const VulkanDevice& device, const RenderTargetFormats& formats,
                   VkPipelineLayout pipelineLayout, RenderContext& context);
    ~SkyboxRenderer();

    SkyboxRenderer(const SkyboxRenderer&)            = delete;
    SkyboxRenderer& operator=(const SkyboxRenderer&) = delete;

    void setEnabled(bool on) { enabled_ = on; }
    bool enabled() const { return enabled_; }

    // Camera descriptor set 0 must already be bound.
    void record(VkCommandBuffer cmd) const;

private:
    void createPipeline(const RenderTargetFormats& formats, VkPipelineLayout pipelineLayout);

    const VulkanDevice& device_;
    RenderContext&      context_;

    VkPipeline pipeline_ = VK_NULL_HANDLE;
    Mesh       mesh_{};
    bool       enabled_ = true;
};
