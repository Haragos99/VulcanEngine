#pragma once
// -----------------------------------------------------------------------------
// CameraUniformBuffer: owns descriptor set 0 (the per-frame camera UBO) - the
// layout, the host-mapped buffers and the descriptor sets.
// -----------------------------------------------------------------------------
#include "DescriptorAllocator.hpp"
#include "RenderTypes.hpp"
#include "VulkanDevice.hpp"

#include <vector>

class CameraUniformBuffer {
public:
    CameraUniformBuffer(const VulkanDevice& device, DescriptorAllocator& descriptors);
    ~CameraUniformBuffer();

    CameraUniformBuffer(const CameraUniformBuffer&)            = delete;
    CameraUniformBuffer& operator=(const CameraUniformBuffer&) = delete;

    void update(uint32_t frame, const UniformBufferObject& ubo);
    void bind(VkCommandBuffer cmd, VkPipelineLayout pipelineLayout, uint32_t frame) const;

    VkDescriptorSetLayout layout() const { return layout_; }

private:
    const VulkanDevice& device_;

    VkDescriptorSetLayout        layout_ = VK_NULL_HANDLE;
    std::vector<VkDescriptorSet> sets_; // freed with the DescriptorAllocator
    std::vector<GpuBuffer>       buffers_;
};
