#include "CameraUniformBuffer.hpp"

#include <cstring>
#include <string>

CameraUniformBuffer::CameraUniformBuffer(const VulkanDevice& device,
                                         DescriptorAllocator& descriptors)
    : device_(device) {
    VkDevice dev = device_.handle();
    layout_ = createSetLayout(
        dev, {{0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT}},
        "Camera set layout");

    const VkDeviceSize size = sizeof(UniformBufferObject);
    buffers_.resize(kMaxFramesInFlight);
    sets_.resize(kMaxFramesInFlight);
    for (int i = 0; i < kMaxFramesInFlight; ++i) {
        const std::string frame = ", frame " + std::to_string(i);
        buffers_[i] = device_.createBuffer(size, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                                           BufferMemory::HostWritable, "Camera UBO" + frame);
        sets_[i] = descriptors.allocate(layout_, "Camera set" + frame).handle;
        writeUniformBuffer(dev, sets_[i], 0, buffers_[i].handle, size);
    }
}

CameraUniformBuffer::~CameraUniformBuffer() {
    VkDevice dev = device_.handle();
    for (GpuBuffer& buffer : buffers_) device_.destroyBuffer(buffer);
    if (layout_) vkDestroyDescriptorSetLayout(dev, layout_, nullptr);
}

void CameraUniformBuffer::update(uint32_t frame, const UniformBufferObject& ubo) {
    std::memcpy(buffers_[frame].mapped, &ubo, sizeof(ubo));
}

void CameraUniformBuffer::bind(VkCommandBuffer cmd, VkPipelineLayout pipelineLayout,
                               uint32_t frame) const {
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 0, 1,
                            &sets_[frame], 0, nullptr);
}
