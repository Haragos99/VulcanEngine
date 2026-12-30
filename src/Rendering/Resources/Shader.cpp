#include "Shader.hpp"
#include "PipelineDesc.hpp"
#include "VertexLayout.hpp"

Shader::~Shader() {
    if (solidPipeline_)     vkDestroyPipeline(device_, solidPipeline_, nullptr);
    if (wireframePipeline_) vkDestroyPipeline(device_, wireframePipeline_, nullptr);
}

void Shader::load(VkDevice device, const RenderTargetFormats& formats, VkPipelineLayout layout,
                  const std::string& vertSpv, const std::string& fragSpv) {
    device_ = device;

    PipelineDesc desc;
    desc.name           = fragSpv + " solid pipeline";
    desc.vertexShader   = vertSpv;
    desc.fragmentShader = fragSpv;
    desc.layout         = layout;
    desc.formats        = formats;
    desc.vertexInput    = VertexLayout::vertexInput();
    solidPipeline_ = createGraphicsPipeline(device_, desc);

    desc.name        = fragSpv + " wireframe pipeline";
    desc.polygonMode = VK_POLYGON_MODE_LINE;
    wireframePipeline_ = createGraphicsPipeline(device_, desc);
}

void Shader::bind(VkCommandBuffer cmd, bool wireframe) const {
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                      wireframe ? wireframePipeline_ : solidPipeline_);
}
