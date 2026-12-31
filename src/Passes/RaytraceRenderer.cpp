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

RaytraceRenderer::RaytraceRenderer(const VulkanDevice& device, DescriptorAllocator& descriptors,
                                   const RenderTargetFormats& formats)
    : device_(device) {
    createDescriptors(descriptors);
    createPipeline(formats);
}

RaytraceRenderer::~RaytraceRenderer() {
    VkDevice dev = device_.handle();
    for (GpuBuffer& buffer : buffers_) device_.destroyBuffer(buffer);
    if (pipeline_)       vkDestroyPipeline(dev, pipeline_, nullptr);
    if (pipelineLayout_) vkDestroyPipelineLayout(dev, pipelineLayout_, nullptr);
    if (setLayout_)      vkDestroyDescriptorSetLayout(dev, setLayout_, nullptr);
}

void RaytraceRenderer::createDescriptors(DescriptorAllocator& descriptors) {
    VkDevice dev = device_.handle();
    setLayout_ = createSetLayout(
        dev, {{0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_FRAGMENT_BIT}},
        "Raytracer set layout");

    VkPipelineLayoutCreateInfo plci{};
    plci.sType          = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    plci.setLayoutCount = 1;
    plci.pSetLayouts    = &setLayout_;
    check(vkCreatePipelineLayout(dev, &plci, nullptr, &pipelineLayout_), "rt pipeline layout");
    vkdebug::setName(dev, pipelineLayout_, "Raytracer pipeline layout");

    const VkDeviceSize size = sizeof(RaytraceUBO);
    buffers_.resize(kMaxFramesInFlight);
    sets_.resize(kMaxFramesInFlight);
    for (int i = 0; i < kMaxFramesInFlight; ++i) {
        const std::string frame = ", frame " + std::to_string(i);
        buffers_[i] = device_.createBuffer(size, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                                           BufferMemory::HostWritable, "Raytracer UBO" + frame);
        sets_[i] = descriptors.allocate(setLayout_, "Raytracer set" + frame).handle;
        writeUniformBuffer(dev, sets_[i], 0, buffers_[i].handle, size);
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
