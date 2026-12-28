#include "SkyboxRenderer.hpp"
#include "Cube.hpp"
#include "DebugUtils.hpp"
#include "VertexLayout.hpp"
#include "VulkanUtils.hpp"

#include <array>

using namespace vkutil;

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
    VkShaderModule vert = device_.createShaderModule(readShader("skybox.vert.spv"));
    VkShaderModule frag = device_.createShaderModule(readShader("skybox.frag.spv"));

    VkPipelineShaderStageCreateInfo vs{};
    vs.sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    vs.stage  = VK_SHADER_STAGE_VERTEX_BIT;
    vs.module = vert;
    vs.pName  = "main";

    VkPipelineShaderStageCreateInfo fs{};
    fs.sType  = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    fs.stage  = VK_SHADER_STAGE_FRAGMENT_BIT;
    fs.module = frag;
    fs.pName  = "main";

    VkPipelineShaderStageCreateInfo stages[] = {vs, fs};

    auto binding = VertexLayout::bindingDescription();
    auto attrs   = VertexLayout::attributeDescriptions();
    VkPipelineVertexInputStateCreateInfo vertexInput{};
    vertexInput.sType                           = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertexInput.vertexBindingDescriptionCount   = 1;
    vertexInput.pVertexBindingDescriptions      = &binding;
    vertexInput.vertexAttributeDescriptionCount = static_cast<uint32_t>(attrs.size());
    vertexInput.pVertexAttributeDescriptions    = attrs.data();

    VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
    inputAssembly.sType    = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineViewportStateCreateInfo viewportState{};
    viewportState.sType         = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportState.viewportCount = 1;
    viewportState.scissorCount  = 1;

    VkPipelineRasterizationStateCreateInfo raster{};
    raster.sType       = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    raster.polygonMode = VK_POLYGON_MODE_FILL;
    raster.cullMode    = VK_CULL_MODE_NONE; // the view sits inside the cube
    raster.frontFace   = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    raster.lineWidth   = 1.0f;

    VkPipelineMultisampleStateCreateInfo multisample{};
    multisample.sType                = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    // Depth test on but no depth write; the sky sits at the far plane (z = w).
    VkPipelineDepthStencilStateCreateInfo depthStencil{};
    depthStencil.sType            = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depthStencil.depthTestEnable  = VK_TRUE;
    depthStencil.depthWriteEnable = VK_FALSE;
    depthStencil.depthCompareOp   = VK_COMPARE_OP_LESS_OR_EQUAL;

    VkPipelineColorBlendAttachmentState blendAttachment{};
    blendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                                     VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    blendAttachment.blendEnable = VK_FALSE;

    VkPipelineColorBlendStateCreateInfo colorBlend{};
    colorBlend.sType           = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlend.attachmentCount = 1;
    colorBlend.pAttachments    = &blendAttachment;

    std::array<VkDynamicState, 2> dynamics = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dynamicState{};
    dynamicState.sType             = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamicState.dynamicStateCount = static_cast<uint32_t>(dynamics.size());
    dynamicState.pDynamicStates    = dynamics.data();

    const VkPipelineRenderingCreateInfo renderingInfo = formats.pipelineInfo();
    VkGraphicsPipelineCreateInfo pipeInfo{};
    pipeInfo.sType               = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipeInfo.pNext               = &renderingInfo;
    pipeInfo.stageCount          = 2;
    pipeInfo.pStages             = stages;
    pipeInfo.pVertexInputState   = &vertexInput;
    pipeInfo.pInputAssemblyState = &inputAssembly;
    pipeInfo.pViewportState      = &viewportState;
    pipeInfo.pRasterizationState = &raster;
    pipeInfo.pMultisampleState   = &multisample;
    pipeInfo.pDepthStencilState  = &depthStencil;
    pipeInfo.pColorBlendState    = &colorBlend;
    pipeInfo.pDynamicState       = &dynamicState;
    pipeInfo.layout              = pipelineLayout; // reuses the scene layout (UBO + push)

    check(vkCreateGraphicsPipelines(device_.handle(), VK_NULL_HANDLE, 1, &pipeInfo, nullptr,
                                    &pipeline_),
          "vkCreateGraphicsPipelines(skybox)");
    vkdebug::setName(device_.handle(), pipeline_, "Sky pipeline");

    vkDestroyShaderModule(device_.handle(), frag, nullptr);
    vkDestroyShaderModule(device_.handle(), vert, nullptr);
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
