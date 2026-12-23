#include "Renderer.hpp"

#include "DebugUtils.hpp"
#include "Scene.hpp"
#include "VulkanUtils.hpp"

#include <array>
#include <stdexcept>

using namespace vkutil;

namespace {
VkImageMemoryBarrier2 imageBarrier(VkImage image, VkImageAspectFlags aspect) {
    VkImageMemoryBarrier2 b{};
    b.sType               = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
    b.image               = image;
    b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.subresourceRange    = {aspect, 0, 1, 0, 1};
    return b;
}

void recordBarriers(VkCommandBuffer cmd, const VkImageMemoryBarrier2* barriers, uint32_t count) {
    VkDependencyInfo info{};
    info.sType                   = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    info.imageMemoryBarrierCount = count;
    info.pImageMemoryBarriers    = barriers;
    vkCmdPipelineBarrier2(cmd, &info);
}
} // namespace

Renderer::Renderer(GLFWwindow* window)
    : device_(window),
      swapchain_(device_, window),
      texturePool_(device_),
      cameraUniforms_(device_),
      pipelineLayout_(device_, cameraUniforms_.layout(), texturePool_.layout()),
      context_(std::make_unique<RenderContext>(device_, texturePool_, swapchain_.formats(),
                                               pipelineLayout_.handle())),
      skybox_(device_, swapchain_.formats(), pipelineLayout_.handle(), *context_),
      sceneRenderer_(pipelineLayout_.handle()),
      raytracer_(device_, swapchain_.formats()),
      frames_(device_, swapchain_.imageCount()) {}

Renderer::~Renderer() {
    device_.waitIdle();
}

void Renderer::recreateSwapchain() {
    framebufferResized_ = false;
    swapchain_.recreate(); // leaves the device idle
    frames_.onSwapchainRecreated(swapchain_.imageCount());
}

void Renderer::beginRendering(VkCommandBuffer cmd, uint32_t imageIndex) const {
    // UNDEFINED discards the old contents, which is fine: both images are cleared.
    std::array<VkImageMemoryBarrier2, 2> barriers{};

    // The submit waits for the acquired image at COLOR_ATTACHMENT_OUTPUT. Starting
    // from the same stage makes the layout change happen after that wait.
    VkImageMemoryBarrier2& color = barriers[0];
    color = imageBarrier(swapchain_.image(imageIndex), VK_IMAGE_ASPECT_COLOR_BIT);
    color.oldLayout     = VK_IMAGE_LAYOUT_UNDEFINED;
    color.newLayout     = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    color.srcStageMask  = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
    color.srcAccessMask = VK_ACCESS_2_NONE;
    color.dstStageMask  = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
    color.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT |
                          VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;

    // The depth buffer is shared by all frames in flight, so clearing it must wait
    // for the previous frame's depth writes, which end in the late tests.
    VkImageMemoryBarrier2& depth = barriers[1];
    depth = imageBarrier(swapchain_.depthImage(), VK_IMAGE_ASPECT_DEPTH_BIT);
    depth.oldLayout     = VK_IMAGE_LAYOUT_UNDEFINED;
    depth.newLayout     = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    depth.srcStageMask  = VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
    depth.srcAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    depth.dstStageMask  = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT |
                          VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
    depth.dstAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT |
                          VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    recordBarriers(cmd, barriers.data(), static_cast<uint32_t>(barriers.size()));

    VkRenderingAttachmentInfo colorTarget{};
    colorTarget.sType            = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    colorTarget.imageView        = swapchain_.imageView(imageIndex);
    colorTarget.imageLayout      = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colorTarget.loadOp           = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colorTarget.storeOp          = VK_ATTACHMENT_STORE_OP_STORE;
    colorTarget.clearValue.color = {{clearColor_.r, clearColor_.g, clearColor_.b, clearColor_.a}};

    VkRenderingAttachmentInfo depthTarget{};
    depthTarget.sType                   = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    depthTarget.imageView               = swapchain_.depthView();
    depthTarget.imageLayout             = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    depthTarget.loadOp                  = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depthTarget.storeOp                 = VK_ATTACHMENT_STORE_OP_DONT_CARE; // not read later
    depthTarget.clearValue.depthStencil = {1.0f, 0};

    VkRenderingInfo info{};
    info.sType                = VK_STRUCTURE_TYPE_RENDERING_INFO;
    info.renderArea.extent    = swapchain_.extent();
    info.layerCount           = 1;
    info.colorAttachmentCount = 1;
    info.pColorAttachments    = &colorTarget;
    info.pDepthAttachment     = &depthTarget;
    vkCmdBeginRendering(cmd, &info);
}

void Renderer::endRendering(VkCommandBuffer cmd, uint32_t imageIndex) const {
    vkCmdEndRendering(cmd);

    // Nothing in this command buffer uses the image after this, so there is no
    // destination stage: presentation waits on the render-finished semaphore.
    VkImageMemoryBarrier2 present = imageBarrier(swapchain_.image(imageIndex),
                                                 VK_IMAGE_ASPECT_COLOR_BIT);
    present.oldLayout     = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    present.newLayout     = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    present.srcStageMask  = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
    present.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    present.dstStageMask  = VK_PIPELINE_STAGE_2_NONE;
    present.dstAccessMask = VK_ACCESS_2_NONE;
    recordBarriers(cmd, &present, 1);
}

void Renderer::recordCommandBuffer(VkCommandBuffer cmd, uint32_t imageIndex,
                                   const Scene& scene, RenderMode mode) {
    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    check(vkBeginCommandBuffer(cmd, &begin), "vkBeginCommandBuffer");

    beginRendering(cmd, imageIndex);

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

    endRendering(cmd, imageIndex);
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
