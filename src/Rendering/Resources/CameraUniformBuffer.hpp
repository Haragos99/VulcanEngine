#pragma once
// -----------------------------------------------------------------------------
// CameraUniformBuffer: owns descriptor set 0 (the per-frame camera UBO) - the
// layout, the pool, the host-mapped buffers and the descriptor sets.
// -----------------------------------------------------------------------------
#include "RenderTypes.hpp"
#include "VulkanDevice.hpp"

#include <vector>

class CameraUniformBuffer {
public:
    explicit CameraUniformBuffer(const VulkanDevice& device);
    ~CameraUniformBuffer();

    CameraUniformBuffer(const CameraUniformBuffer&)            = delete;
    CameraUniformBuffer& operator=(const CameraUniformBuffer&) = delete;

    void update(uint32_t frame, const UniformBufferObject& ubo);
    void bind(VkCommandBuffer cmd, VkPipelineLayout pipelineLayout, uint32_t frame) const;

    VkDescriptorSetLayout layout() const { return layout_; }

private:
    const VulkanDevice& device_;

    VkDescriptorSetLayout        layout_ = VK_NULL_HANDLE;
    VkDescriptorPool             pool_   = VK_NULL_HANDLE;
    std::vector<VkDescriptorSet> sets_;
    std::vector<VkBuffer>        buffers_;
    std::vector<VkDeviceMemory>  memory_;
    std::vector<void*>           mapped_;
};
