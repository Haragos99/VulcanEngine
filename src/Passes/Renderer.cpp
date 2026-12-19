#include "Renderer.hpp"

#include "DebugUtils.hpp"
#include "Scene.hpp"
#include "VulkanUtils.hpp"

#include <array>
#include <stdexcept>

using namespace vkutil;

Renderer::Renderer(GLFWwindow* window)
    : device_(window),
      swapchain_(device_, window),
      texturePool_(device_),
      cameraUniforms_(device_),
      pipelineLayout_(device_, cameraUniforms_.layout(), texturePool_.layout()),
      context_(std::make_unique<RenderContext>(device_, texturePool_, swapchain_.renderPass(),
                                               pipelineLayout_.handle())),
      skybox_(device_, swapchain_.renderPass(), pipelineLayout_.handle(), *context_),
      sceneRenderer_(pipelineLayout_.handle()),
      raytracer_(device_, swapchain_.renderPass()),
      frames_(device_, swapchain_.imageCount()) {}

Renderer::~Renderer() {
    device_.waitIdle();
}

void Renderer::recreateSwapchain() {
    framebufferResized_ = false;
    swapchain_.recreate(); // leaves the device idle
    frames_.onSwapchainRecreated(swapchain_.imageCount());
}

void Renderer::recordCommandBuffer(VkCommandBuffer cmd, uint32_t imageIndex,
                                   const Scene& scene, RenderMode mode) {
    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    check(vkBeginCommandBuffer(cmd, &begin), "vkBeginCommandBuffer");

    std::array<VkClearValue, 2> clears{};
    clears[0].color        = {{clearColor_.r, clearColor_.g, clearColor_.b, clearColor_.a}};
    clears[1].depthStencil = {1.0f, 0};

    VkRenderPassBeginInfo rp{};
    rp.sType             = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rp.renderPass        = swapchain_.renderPass();
    rp.framebuffer       = swapchain_.framebuffer(imageIndex);
    rp.renderArea.extent = swapchain_.extent();
    rp.clearValueCount   = static_cast<uint32_t>(clears.size());
    rp.pClearValues      = clears.data();
    vkCmdBeginRenderPass(cmd, &rp, VK_SUBPASS_CONTENTS_INLINE);

    VkViewport viewport{};
    viewport.width    = static_cast<float>(swapchain_.extent().width);
    viewport.height   = static_cast<float>(swapchain_.extent().height);
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(cmd, 0, 1, &viewport);
    VkRect2D scissor{{0, 0}, swapchain_.extent()};
    vkCmdSetScissor(cmd, 0, 1, &scissor);

    if (mode == RenderMode::Raytrace) {
        const vkdebug::ScopedLabel label(cmd, "Raytrace");
        raytracer_.record(cmd, currentFrame_);
    } else {
        cameraUniforms_.bind(cmd, pipelineLayout_.handle(), currentFrame_);
        {
            const vkdebug::ScopedLabel label(cmd, "Sky");
            skybox_.record(cmd);
        }
        const vkdebug::ScopedLabel label(cmd, "Scene objects");
        sceneRenderer_.record(cmd, scene, mode);
    }

    if (uiCallback_) {
        const vkdebug::ScopedLabel label(cmd, "UI");
        uiCallback_(cmd);
    }

    vkCmdEndRenderPass(cmd);
    check(vkEndCommandBuffer(cmd), "vkEndCommandBuffer");
}

void Renderer::drawFrame(const FrameView& view, const Scene& scene, RenderMode mode) {
    frames_.waitForFrame(currentFrame_);

    uint32_t imageIndex = 0;
    VkResult acquire = vkAcquireNextImageKHR(device_.handle(), swapchain_.handle(), UINT64_MAX,
                                             frames_.imageAvailable(currentFrame_),
                                             VK_NULL_HANDLE, &imageIndex);
    if (acquire == VK_ERROR_OUT_OF_DATE_KHR) { recreateSwapchain(); return; }
    if (acquire != VK_SUCCESS && acquire != VK_SUBOPTIMAL_KHR)
        throw std::runtime_error("vkAcquireNextImageKHR failed");

    UniformBufferObject ubo{};
    ubo.view = view.view;
    ubo.proj = view.proj;
    cameraUniforms_.update(currentFrame_, ubo);

    if (mode == RenderMode::Raytrace)
        raytracer_.update(currentFrame_, vmath::inverse(view.proj * view.view),
                          view.cameraPosition, scene);

    frames_.resetFrame(currentFrame_);
    VkCommandBuffer cmd = frames_.commandBuffer(currentFrame_);
    recordCommandBuffer(cmd, imageIndex, scene, mode);

    VkSemaphore waitSem[]   = {frames_.imageAvailable(currentFrame_)};
    VkSemaphore signalSem[] = {frames_.renderFinished(imageIndex)};
    VkPipelineStageFlags waitStages[] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};

    VkSubmitInfo submit{};
    submit.sType                = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit.waitSemaphoreCount   = 1;
    submit.pWaitSemaphores      = waitSem;
    submit.pWaitDstStageMask    = waitStages;
    submit.commandBufferCount   = 1;
    submit.pCommandBuffers      = &cmd;
    submit.signalSemaphoreCount = 1;
    submit.pSignalSemaphores    = signalSem;
    check(vkQueueSubmit(device_.graphicsQueue(), 1, &submit,
                        frames_.inFlightFence(currentFrame_)), "vkQueueSubmit");

    VkSwapchainKHR swapchains[] = {swapchain_.handle()};
    VkPresentInfoKHR present{};
    present.sType              = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    present.waitSemaphoreCount = 1;
    present.pWaitSemaphores    = signalSem;
    present.swapchainCount     = 1;
    present.pSwapchains        = swapchains;
    present.pImageIndices      = &imageIndex;

    VkResult result = vkQueuePresentKHR(device_.presentQueue(), &present);
    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR || framebufferResized_) {
        recreateSwapchain();
    } else if (result != VK_SUCCESS) {
        throw std::runtime_error("vkQueuePresentKHR failed");
    }

    currentFrame_ = (currentFrame_ + 1) % kMaxFramesInFlight;
}
