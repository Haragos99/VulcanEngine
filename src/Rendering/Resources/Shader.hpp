#pragma once
// -----------------------------------------------------------------------------
// Shader: owns the graphics pipeline(s) built from a vertex/fragment SPIR-V
// pair. Mirrors the DirectXEngine Shader class: scene objects own a Shader and
// bind it when they draw. The caller provides the target formats + pipeline layout.
// -----------------------------------------------------------------------------
#include "RenderTargetFormats.hpp"

#include <vulkan/vulkan.h>
#include <string>

class Shader {
public:
    Shader() = default;
    ~Shader();

    Shader(const Shader&)            = delete;
    Shader& operator=(const Shader&) = delete;

    // Builds a solid (filled) and a wireframe (line) pipeline for the given formats.
    void load(VkDevice device, const RenderTargetFormats& formats, VkPipelineLayout layout,
              const std::string& vertSpv, const std::string& fragSpv);

    // Binds the solid or wireframe pipeline.
    void bind(VkCommandBuffer cmd, bool wireframe) const;

private:
    VkShaderModule createModule(const std::string& spvFile) const;

    VkDevice   device_           = VK_NULL_HANDLE;
    VkPipeline solidPipeline_    = VK_NULL_HANDLE;
    VkPipeline wireframePipeline_= VK_NULL_HANDLE;
};
