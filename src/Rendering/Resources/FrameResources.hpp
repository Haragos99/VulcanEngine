#pragma once
// -----------------------------------------------------------------------------
// FrameResources: the per-frame-in-flight command buffers and synchronisation
// primitives. Single Responsibility: CPU/GPU frame pacing resources.
// -----------------------------------------------------------------------------
#include "RenderTypes.hpp"
#include "VulkanDevice.hpp"

#include <vector>

class FrameResources {
public:
    FrameResources(const VulkanDevice& device, uint32_t swapImageCount);
    ~FrameResources();

    FrameResources(const FrameResources&)            = delete;
    FrameResources& operator=(const FrameResources&) = delete;

    VkCommandBuffer commandBuffer(uint32_t frame)      const { return commandBuffers_[frame]; }
    VkFence         inFlightFence(uint32_t frame)      const { return inFlightFences_[frame]; }
    VkSemaphore     imageAvailable(uint32_t frame)     const { return imageAvailable_[frame]; }
    VkSemaphore     renderFinished(uint32_t imageIdx)  const { return renderFinished_[imageIdx]; }

    // Blocks until the given frame's previous submission has completed.
    void waitForFrame(uint32_t frame) const;
    void resetFrame(uint32_t frame) const;

private:
    const VulkanDevice& device_;

    std::vector<VkCommandBuffer> commandBuffers_;
    std::vector<VkSemaphore>     imageAvailable_;
    std::vector<VkSemaphore>     renderFinished_;
    std::vector<VkFence>         inFlightFences_;
};
