#include "Graphics.hpp"
#include "VulkanUtils.hpp"

#include <array>
#include <vector>
#include <cstring>
#include <cmath>
#include <algorithm>

using namespace vkutil;

// Fullscreen sphere raytracer, toggled via RenderMode::Raytrace. Mirrors the
// DirectXEngine Raytracer: a screen-filling triangle whose fragment shader
// traces the scene's spheres and a ground plane with simple Phong shading.

void Graphics::createRaytracer() {
    // Descriptor set layout: a single uniform buffer visible to the fragment shader.
    VkDescriptorSetLayoutBinding uboBinding{};
    uboBinding.binding         = 0;
    uboBinding.descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    uboBinding.descriptorCount = 1;
    uboBinding.stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutCreateInfo slci{};
    slci.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    slci.bindingCount = 1;
    slci.pBindings    = &uboBinding;
    check(vkCreateDescriptorSetLayout(device, &slci, nullptr, &rtSetLayout), "rtSetLayout");

    VkPipelineLayoutCreateInfo plci{};
    plci.sType          = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    plci.setLayoutCount = 1;
    plci.pSetLayouts    = &rtSetLayout;
    check(vkCreatePipelineLayout(device, &plci, nullptr, &rtPipelineLayout), "rtPipelineLayout");

    // Per-frame uniform buffers.
    VkDeviceSize size = sizeof(RaytraceUBO);
    rtUniformBuffers.resize(MAX_FRAMES_IN_FLIGHT);
    rtUniformMemory.resize(MAX_FRAMES_IN_FLIGHT);
    rtUniformMapped.resize(MAX_FRAMES_IN_FLIGHT);
    for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
        createBuffer(size, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                     VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                     rtUniformBuffers[i], rtUniformMemory[i]);
        vkMapMemory(device, rtUniformMemory[i], 0, size, 0, &rtUniformMapped[i]);
    }

    // Descriptor pool + sets.
    VkDescriptorPoolSize poolSize{};
    poolSize.type            = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    poolSize.descriptorCount = MAX_FRAMES_IN_FLIGHT;
    VkDescriptorPoolCreateInfo pci{};
    pci.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    pci.poolSizeCount = 1;
    pci.pPoolSizes    = &poolSize;
    pci.maxSets       = MAX_FRAMES_IN_FLIGHT;
    check(vkCreateDescriptorPool(device, &pci, nullptr, &rtDescriptorPool), "rtDescriptorPool");

    std::vector<VkDescriptorSetLayout> layouts(MAX_FRAMES_IN_FLIGHT, rtSetLayout);
    VkDescriptorSetAllocateInfo ai{};
    ai.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    ai.descriptorPool     = rtDescriptorPool;
    ai.descriptorSetCount = MAX_FRAMES_IN_FLIGHT;
    ai.pSetLayouts        = layouts.data();
    rtDescriptorSets.resize(MAX_FRAMES_IN_FLIGHT);
    check(vkAllocateDescriptorSets(device, &ai, rtDescriptorSets.data()), "rtDescriptorSets");

    for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
        VkDescriptorBufferInfo bi{};
        bi.buffer = rtUniformBuffers[i];
        bi.offset = 0;
        bi.range  = sizeof(RaytraceUBO);
        VkWriteDescriptorSet w{};
        w.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        w.dstSet          = rtDescriptorSets[i];
        w.dstBinding      = 0;
        w.descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        w.descriptorCount = 1;
        w.pBufferInfo     = &bi;
        vkUpdateDescriptorSets(device, 1, &w, 0, nullptr);
    }

    // Fullscreen pipeline (no vertex input, no depth).
    auto vertCode = readFile("rt.vert.spv");
    auto fragCode = readFile("rt.frag.spv");
    VkShaderModule vert = createShaderModule(vertCode);
    VkShaderModule frag = createShaderModule(fragCode);

    VkPipelineShaderStageCreateInfo vs{};
    vs.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    vs.stage = VK_SHADER_STAGE_VERTEX_BIT; vs.module = vert; vs.pName = "main";
    VkPipelineShaderStageCreateInfo fs{};
    fs.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    fs.stage = VK_SHADER_STAGE_FRAGMENT_BIT; fs.module = frag; fs.pName = "main";
    VkPipelineShaderStageCreateInfo stages[] = {vs, fs};

    VkPipelineVertexInputStateCreateInfo vertexInput{};
    vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;

    VkPipelineInputAssemblyStateCreateInfo ia{};
    ia.sType    = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineViewportStateCreateInfo vp{};
    vp.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    vp.viewportCount = 1; vp.scissorCount = 1;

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

    VkGraphicsPipelineCreateInfo pi{};
    pi.sType               = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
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
    pi.layout              = rtPipelineLayout;
    pi.renderPass          = renderPass;
    pi.subpass             = 0;
    check(vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &pi, nullptr, &rtPipeline),
          "vkCreateGraphicsPipelines(raytracer)");

    vkDestroyShaderModule(device, frag, nullptr);
    vkDestroyShaderModule(device, vert, nullptr);
}

void Graphics::updateRaytraceUBO(uint32_t frame) {
    RaytraceUBO ubo{};
    float aspect = swapExtent.height == 0 ? 1.0f
                 : static_cast<float>(swapExtent.width) / static_cast<float>(swapExtent.height);
    vmath::mat4 proj = vmath::perspective(vmath::radians(cam.fovDegrees), aspect, 0.1f, 100.0f);
    vmath::mat4 view = cam.view();
    ubo.invViewProj  = vmath::inverse(proj * view);
    ubo.camPos       = vmath::vec4(cam.position(), 1.0f);

    int count = 0;
    for (const auto& obj : objects) {
        if (auto* s = dynamic_cast<Sphere*>(obj.get())) {
            if (count >= 16) break;
            float radius = 0.5f * std::max(s->scale.x, std::max(s->scale.y, s->scale.z));
            ubo.spheres[count++] = vmath::vec4(s->position, radius);
        }
    }
    ubo.count = count;
    std::memcpy(rtUniformMapped[frame], &ubo, sizeof(ubo));
}
