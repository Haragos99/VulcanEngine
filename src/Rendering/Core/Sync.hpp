#pragma once
// -----------------------------------------------------------------------------
// Synchronization helpers (Vulkan 1.3 synchronization2). Every barrier names its
// own stages next to its access masks, so each one can be read on its own:
//   src = the work to wait for, dst = the work that has to wait.
// -----------------------------------------------------------------------------
#include "VulkanUtils.hpp"

#include <cstdint>
#include <vulkan/vulkan.h>

namespace vksync {

// Covers mip 0 and layer 0; the caller fills in layouts, stages and accesses.
inline VkImageMemoryBarrier2 imageBarrier(VkImage image, VkImageAspectFlags aspect) {
    VkImageMemoryBarrier2 b{};
    b.sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
    b.image               = image;
    b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.subresourceRange    = {aspect, 0, 1, 0, 1};
    return b;
}

inline void recordBarriers(VkCommandBuffer cmd, const VkImageMemoryBarrier2* barriers,
                           uint32_t count) {
    VkDependencyInfo info{};
    info.sType                   = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    info.imageMemoryBarrierCount = count;
    info.pImageMemoryBarriers    = barriers;
    vkCmdPipelineBarrier2(cmd, &info);
}

// For buffers: no layout to change, so a global barrier is enough.
inline void recordMemoryBarrier(VkCommandBuffer cmd,
                                VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess,
                                VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess) {
    VkMemoryBarrier2 b{};
    b.sType         = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
    b.srcStageMask  = srcStage;
    b.srcAccessMask = srcAccess;
    b.dstStageMask  = dstStage;
    b.dstAccessMask = dstAccess;

    VkDependencyInfo info{};
    info.sType              = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    info.memoryBarrierCount = 1;
    info.pMemoryBarriers    = &b;
    vkCmdPipelineBarrier2(cmd, &info);
}

inline VkSemaphoreSubmitInfo semaphoreInfo(VkSemaphore semaphore, VkPipelineStageFlags2 stage) {
    VkSemaphoreSubmitInfo info{};
    info.sType     = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
    info.semaphore = semaphore;
    info.stageMask = stage;
    return info;
}

// Submits one command buffer. `wait`, `signal` and `fence` are optional.
inline void submit(VkQueue queue, VkCommandBuffer cmd,
                   const VkSemaphoreSubmitInfo* wait = nullptr,
                   const VkSemaphoreSubmitInfo* signal = nullptr,
                   VkFence fence = VK_NULL_HANDLE) {
    VkCommandBufferSubmitInfo cmdInfo{};
    cmdInfo.sType         = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
    cmdInfo.commandBuffer = cmd;

    VkSubmitInfo2 info{};
    info.sType                    = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
    info.waitSemaphoreInfoCount   = wait ? 1 : 0;
    info.pWaitSemaphoreInfos      = wait;
    info.commandBufferInfoCount   = 1;
    info.pCommandBufferInfos      = &cmdInfo;
    info.signalSemaphoreInfoCount = signal ? 1 : 0;
    info.pSignalSemaphoreInfos    = signal;
    vkutil::check(vkQueueSubmit2(queue, 1, &info, fence), "vkQueueSubmit2");
}

} // namespace vksync
