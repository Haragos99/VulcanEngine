#include "SkyboxRenderer.hpp"
#include "Cube.hpp"
#include "PipelineDesc.hpp"
#include "VertexLayout.hpp"

SkyboxRenderer::SkyboxRenderer(const VulkanDevice& device, const RenderTargetFormats& formats,
                               VkPipelineLayout pipelineLayout, RenderContext& context)
    : device_(device), context_(context) {
    mesh_ = context_.createMesh(Cube::buildGeometry(), "Sky cube");
    createPipeline(formats, pipelineLayout);
}

SkyboxRenderer::~SkyboxRenderer() {
    context_.destroyMesh(mesh_);
    if (pipeline_) vkDestroyPipeline(device_.handle(), pipeline_, nullptr);
}

void SkyboxRenderer::createPipeline(const RenderTargetFormats& formats,
                                    VkPipelineLayout pipelineLayout) {
    PipelineDesc desc;
    desc.name           = "Sky pipeline";
    desc.vertexShader   = "skybox.vert.spv";
    desc.fragmentShader = "skybox.frag.spv";
    desc.layout         = pipelineLayout; // reuses the scene layout (UBO + push)
    desc.formats        = formats;
    desc.vertexInput    = VertexLayout::vertexInput();
    // The sky sits exactly on the far plane (z = w), where the depth buffer was
    // cleared to 1: LESS would reject it. It must not write depth itself.
    desc.depthWrite     = false;
    desc.depthCompare   = VK_COMPARE_OP_LESS_OR_EQUAL;
    pipeline_ = createGraphicsPipeline(device_.handle(), desc);
}

void SkyboxRenderer::record(VkCommandBuffer cmd) const {
    if (!enabled_ || mesh_.indexCount == 0)
        return;
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_);
    VkDeviceSize offset = 0;
    vkCmdBindVertexBuffers(cmd, 0, 1, &mesh_.vertexBuffer.handle, &offset);
    vkCmdBindIndexBuffer(cmd, mesh_.indexBuffer.handle, 0, VK_INDEX_TYPE_UINT32);
    vkCmdDrawIndexed(cmd, mesh_.indexCount, 1, 0, 0, 0);
}
