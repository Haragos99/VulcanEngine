#include "CameraUniformBuffer.hpp"
#include "DebugUtils.hpp"
#include "VulkanUtils.hpp"

#include <cstring>

using namespace vkutil;

CameraUniformBuffer::CameraUniformBuffer(const VulkanDevice& device) : device_(device) {
    VkDevice dev = device_.handle();

    VkDescriptorSetLayoutBinding uboBinding{};
    uboBinding.binding         = 0;
    uboBinding.descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    uboBinding.descriptorCount = 1;
    uboBinding.stageFlags      = VK_SHADER_STAGE_VERTEX_BIT;

    VkDescriptorSetLayoutCreateInfo lci{};
    lci.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    lci.bindingCount = 1;
    lci.pBindings    = &uboBinding;
    check(vkCreateDescriptorSetLayout(dev, &lci, nullptr, &layout_),
          "vkCreateDescriptorSetLayout(camera)");
    vkdebug::setName(dev, layout_, "Camera set layout");

    const VkDeviceSize size = sizeof(UniformBufferObject);
    buffers_.resize(kMaxFramesInFlight);
    for (int i = 0; i < kMaxFramesInFlight; ++i) {
        buffers_[i] = device_.createBuffer(size, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                                           BufferMemory::HostWritable,
                                           "Camera UBO, frame " + std::to_string(i));
    }

    VkDescriptorPoolSize poolSize{};
    poolSize.type            = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    poolSize.descriptorCount = kMaxFramesInFlight;

    VkDescriptorPoolCreateInfo pci{};
    pci.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    pci.poolSizeCount = 1;
    pci.pPoolSizes    = &poolSize;
    pci.maxSets       = kMaxFramesInFlight;
    check(vkCreateDescriptorPool(dev, &pci, nullptr, &pool_), "vkCreateDescriptorPool(camera)");
    vkdebug::setName(dev, pool_, "Camera descriptor pool");

    std::vector<VkDescriptorSetLayout> layouts(kMaxFramesInFlight, layout_);
    VkDescriptorSetAllocateInfo ai{};
    ai.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    ai.descriptorPool     = pool_;
    ai.descriptorSetCount = kMaxFramesInFlight;
    ai.pSetLayouts        = layouts.data();
    sets_.resize(kMaxFramesInFlight);
    check(vkAllocateDescriptorSets(dev, &ai, sets_.data()), "vkAllocateDescriptorSets(camera)");

    for (int i = 0; i < kMaxFramesInFlight; ++i) {
        VkDescriptorBufferInfo bufInfo{};
        bufInfo.buffer = buffers_[i].handle;
        bufInfo.offset = 0;
        bufInfo.range  = sizeof(UniformBufferObject);

        VkWriteDescriptorSet write{};
        write.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write.dstSet          = sets_[i];
        write.dstBinding      = 0;
        write.descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        write.descriptorCount = 1;
        write.pBufferInfo     = &bufInfo;
        vkUpdateDescriptorSets(dev, 1, &write, 0, nullptr);
        vkdebug::setName(dev, sets_[i], "Camera set, frame " + std::to_string(i));
    }
}

CameraUniformBuffer::~CameraUniformBuffer() {
    VkDevice dev = device_.handle();
    for (GpuBuffer& buffer : buffers_) device_.destroyBuffer(buffer);
    if (pool_)   vkDestroyDescriptorPool(dev, pool_, nullptr);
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
