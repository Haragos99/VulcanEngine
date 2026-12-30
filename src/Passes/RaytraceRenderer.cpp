#include "RaytraceRenderer.hpp"
#include "Scene.hpp"
#include "DebugUtils.hpp"
#include "PipelineDesc.hpp"
#include "VulkanUtils.hpp"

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
    for (GpuBuffer& buffer : buffers_) device_.destroyBuffer(buffer);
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
    for (int i = 0; i < kMaxFramesInFlight; ++i) {
        buffers_[i] = device_.createBuffer(size, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                                           BufferMemory::HostWritable,
                                           "Raytracer UBO, frame " + std::to_string(i));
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
        bi.buffer = buffers_[i].handle;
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
    // No vertex input: the vertex shader builds a fullscreen triangle.
    PipelineDesc desc;
    desc.name           = "Raytracer pipeline";
    desc.vertexShader   = "rt.vert.spv";
    desc.fragmentShader = "rt.frag.spv";
    desc.layout         = pipelineLayout_;
    desc.formats        = formats;
    desc.depthTest      = false;
    desc.depthWrite     = false;
    pipeline_ = createGraphicsPipeline(device_.handle(), desc);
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

    std::memcpy(buffers_[frame].mapped, &ubo, sizeof(ubo));
}

void RaytraceRenderer::record(VkCommandBuffer cmd, uint32_t frame) const {
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout_, 0, 1,
                            &sets_[frame], 0, nullptr);
    vkCmdDraw(cmd, 3, 1, 0, 0);
}
