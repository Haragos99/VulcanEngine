#include "FrameResources.hpp"
#include "VulkanUtils.hpp"

using namespace vkutil;

FrameResources::FrameResources(const VulkanDevice& device, uint32_t swapImageCount)
    : device_(device) {
    VkDevice dev = device_.handle();

    commandBuffers_.resize(kMaxFramesInFlight);
    VkCommandBufferAllocateInfo ai{};
    ai.sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    ai.commandPool        = device_.commandPool();
    ai.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ai.commandBufferCount = static_cast<uint32_t>(commandBuffers_.size());
    check(vkAllocateCommandBuffers(dev, &ai, commandBuffers_.data()), "vkAllocateCommandBuffers");

    VkSemaphoreCreateInfo si{};
    si.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    VkFenceCreateInfo fi{};
    fi.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fi.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    imageAvailable_.resize(kMaxFramesInFlight);
    inFlightFences_.resize(kMaxFramesInFlight);
    for (int i = 0; i < kMaxFramesInFlight; ++i) {
        check(vkCreateSemaphore(dev, &si, nullptr, &imageAvailable_[i]), "imageAvailable semaphore");
        check(vkCreateFence(dev, &fi, nullptr, &inFlightFences_[i]), "inFlight fence");
    }

    createRenderFinishedSemaphores(swapImageCount);
}

FrameResources::~FrameResources() {
    VkDevice dev = device_.handle();
    for (auto s : imageAvailable_) vkDestroySemaphore(dev, s, nullptr);
    destroyRenderFinishedSemaphores();
    for (auto f : inFlightFences_) vkDestroyFence(dev, f, nullptr);
}

void FrameResources::onSwapchainRecreated(uint32_t swapImageCount) {
    if (swapImageCount == renderFinished_.size()) return;
    destroyRenderFinishedSemaphores();
    createRenderFinishedSemaphores(swapImageCount);
}

// One "render finished" semaphore per swap image: presentation waits on the
// semaphore tied to the image, not to the frame slot.
void FrameResources::createRenderFinishedSemaphores(uint32_t swapImageCount) {
    VkSemaphoreCreateInfo si{};
    si.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    renderFinished_.resize(swapImageCount, VK_NULL_HANDLE);
    for (auto& s : renderFinished_)
        check(vkCreateSemaphore(device_.handle(), &si, nullptr, &s), "renderFinished semaphore");
}

void FrameResources::destroyRenderFinishedSemaphores() {
    for (auto s : renderFinished_) vkDestroySemaphore(device_.handle(), s, nullptr);
    renderFinished_.clear();
}

void FrameResources::waitForFrame(uint32_t frame) const {
    vkWaitForFences(device_.handle(), 1, &inFlightFences_[frame], VK_TRUE, UINT64_MAX);
}

void FrameResources::resetFrame(uint32_t frame) const {
    vkResetFences(device_.handle(), 1, &inFlightFences_[frame]);
    vkResetCommandBuffer(commandBuffers_[frame], 0);
}
