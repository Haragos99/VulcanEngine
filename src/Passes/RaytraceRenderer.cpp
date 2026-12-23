#include "RaytraceRenderer.hpp"
#include "Scene.hpp"
#include "DebugUtils.hpp"
#include "VulkanUtils.hpp"

#include <array>
#include <cstring>

using namespace vkutil;

namespace {
constexpr int kMaxSpheres = 16;
}

RaytraceRenderer::RaytraceRenderer(const VulkanDevice& device,
                                   const RenderTargetFormats& formats)
    : device_(device) {
    createDescriptors();
    createPipeline(formats);
}

RaytraceRenderer::~RaytraceRenderer() {
    VkDevice dev = device_.handle();
    for (size_t i = 0; i < buffers_.size(); ++i) {
        vkDestroyBuffer(dev, buffers_[i], nullptr);
        vkFreeMemory(dev, memory_[i], nullptr);
    }
    if (pipeline_)       vkDestroyPipeline(dev, pipeline_, nullptr);
    if (pipelineLayout_) vkDestroyPipelineLayout(dev, pipelineLayout_, nullptr);
    if (pool_)           vkDestroyDescriptorPool(dev, pool_, nullptr);
    if (setLayout_)      vkDestroyDescriptorSetLayout(dev, setLayout_, nullptr);
}

void RaytraceRenderer::createDescriptors() {
    VkDevice dev = device_.handle();

    VkDescriptorSetLayoutBinding uboBinding{};
    uboBinding.binding         = 0;
    uboBinding.descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    uboBinding.descriptorCount = 1;
    uboBinding.stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutCreateInfo lci{};
    lci.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    lci.bindingCount = 1;
    lci.pBindings    = &uboBinding;
    check(vkCreateDescriptorSetLayout(dev, &lci, nullptr, &setLayout_), "rt set layout");
    vkdebug::setName(dev, setLayout_, "Raytracer set layout");

    VkPipelineLayoutCreateInfo plci{};
    plci.sType          = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    plci.setLayoutCount = 1;
    plci.pSetLayouts    = &setLayout_;
    check(vkCreatePipelineLayout(dev, &plci, nullptr, &pipelineLayout_), "rt pipeline layout");
    vkdebug::setName(dev, pipelineLayout_, "Raytracer pipeline layout");

    const VkDeviceSize size = sizeof(RaytraceUBO);
    buffers_.resize(kMaxFramesInFlight);
    memory_.resize(kMaxFramesInFlight);
    mapped_.resize(kMaxFramesInFlight);
    for (int i = 0; i < kMaxFramesInFlight; ++i) {
        device_.createBuffer(size, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                             VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                             buffers_[i], memory_[i], "Raytracer UBO, frame " + std::to_string(i));
        vkMapMemory(dev, memory_[i], 0, size, 0, &mapped_[i]);
    }

    VkDescriptorPoolSize poolSize{};
    poolSize.type            = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    poolSize.descriptorCount = kMaxFramesInFlight;
    VkDescriptorPoolCreateInfo pci{};
    pci.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    pci.poolSizeCount = 1;
    pci.pPoolSizes    = &poolSize;
    pci.maxSets       = kMaxFramesInFlight;
    check(vkCreateDescriptorPool(dev, &pci, nullptr, &pool_), "rt descriptor pool");
    vkdebug::setName(dev, pool_, "Raytracer descriptor pool");

    std::vector<VkDescriptorSetLayout> layouts(kMaxFramesInFlight, setLayout_);
    VkDescriptorSetAllocateInfo ai{};
    ai.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    ai.descriptorPool     = pool_;
    ai.descriptorSetCount = kMaxFramesInFlight;
    ai.pSetLayouts        = layouts.data();
    sets_.resize(kMaxFramesInFlight);
    check(vkAllocateDescriptorSets(dev, &ai, sets_.data()), "rt descriptor sets");

    for (int i = 0; i < kMaxFramesInFlight; ++i) {
        VkDescriptorBufferInfo bi{};
        bi.buffer = buffers_[i];
        bi.offset = 0;
        bi.range  = sizeof(RaytraceUBO);
        VkWriteDescriptorSet w{};
        w.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        w.dstSet          = sets_[i];
        w.dstBinding      = 0;
        w.descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        w.descriptorCount = 1;
        w.pBufferInfo     = &bi;
        vkUpdateDescriptorSets(dev, 1, &w, 0, nullptr);
        vkdebug::setName(dev, sets_[i], "Raytracer set, frame " + std::to_string(i));
    }
}

void RaytraceRenderer::createPipeline(const RenderTargetFormats& formats) {
    VkDevice dev = device_.handle();
    VkShaderModule vert = device_.createShaderModule(readShader("rt.vert.spv"));
    VkShaderModule frag = device_.createShaderModule(readShader("rt.frag.spv"));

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

    // Fullscreen triangle: the vertex shader synthesises positions from the index.
    VkPipelineVertexInputStateCreateInfo vertexInput{};
    vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

    VkPipelineInputAssemblyStateCreateInfo ia{};
    ia.sType    = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineViewportStateCreateInfo vp{};
    vp.sType         = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    vp.viewportCount = 1;
    vp.scissorCount  = 1;

    VkPipelineRasterizationStateCreateInfo raster{};
    raster.sType       = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    raster.polygonMode = VK_POLYGON_MODE_FILL;
    raster.cullMode    = VK_CULL_MODE_NONE;
    raster.frontFace   = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    raster.lineWidth   = 1.0f;

    VkPipelineMultisampleStateCreateInfo ms{};
    ms.sType                = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineDepthStencilStateCreateInfo ds{};
    ds.sType            = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    ds.depthTestEnable  = VK_FALSE;
    ds.depthWriteEnable = VK_FALSE;

    VkPipelineColorBlendAttachmentState ba{};
    ba.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                        VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    VkPipelineColorBlendStateCreateInfo cb{};
    cb.sType           = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    cb.attachmentCount = 1;
    cb.pAttachments    = &ba;

    std::array<VkDynamicState, 2> dyn = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dynState{};
    dynState.sType             = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynState.dynamicStateCount = static_cast<uint32_t>(dyn.size());
    dynState.pDynamicStates    = dyn.data();

    const VkPipelineRenderingCreateInfo renderingInfo = formats.pipelineInfo();
    VkGraphicsPipelineCreateInfo pi{};
    pi.sType               = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pi.pNext               = &renderingInfo;
    pi.stageCount          = 2;
    pi.pStages             = stages;
    pi.pVertexInputState   = &vertexInput;
    pi.pInputAssemblyState = &ia;
    pi.pViewportState      = &vp;
    pi.pRasterizationState = &raster;
    pi.pMultisampleState   = &ms;
    pi.pDepthStencilState  = &ds;
    pi.pColorBlendState    = &cb;
    pi.pDynamicState       = &dynState;
    pi.layout              = pipelineLayout_;
    check(vkCreateGraphicsPipelines(dev, VK_NULL_HANDLE, 1, &pi, nullptr, &pipeline_),
          "vkCreateGraphicsPipelines(raytracer)");
    vkdebug::setName(dev, pipeline_, "Raytracer pipeline");

    vkDestroyShaderModule(dev, frag, nullptr);
    vkDestroyShaderModule(dev, vert, nullptr);
}

void RaytraceRenderer::update(uint32_t frame, const vmath::mat4& invViewProj,
                              const vmath::vec3& cameraPos, const Scene& scene) {
    RaytraceUBO ubo{};
    ubo.invViewProj = invViewProj;
    ubo.camPos      = vmath::vec4(cameraPos, 1.0f);

    int count = 0;
    for (const auto& obj : scene.objects()) {
        if (count >= kMaxSpheres) break;
        vmath::vec4 sphere{};
        if (obj->analyticSphere(sphere))
            ubo.spheres[count++] = sphere;
    }
    ubo.count = count;

    std::memcpy(mapped_[frame], &ubo, sizeof(ubo));
}

void RaytraceRenderer::record(VkCommandBuffer cmd, uint32_t frame) const {
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout_, 0, 1,
                            &sets_[frame], 0, nullptr);
    vkCmdDraw(cmd, 3, 1, 0, 0);
}
