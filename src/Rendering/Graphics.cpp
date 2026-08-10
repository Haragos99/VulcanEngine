#include "Graphics.hpp"
#include "VulkanUtils.hpp"
#include "Texture.hpp"
#include "Shader.hpp"

#include <array>
#include <cstring>
#include <stdexcept>

using namespace vkutil;

// ============================================================================
//  Lifecycle
// ============================================================================
Graphics::Graphics(GLFWwindow* win, uint32_t w, uint32_t h)
    : window(win), width(w), height(h) {
    initVulkan();
}

Graphics::~Graphics() {
    cleanup();
}

void Graphics::initVulkan() {
    createInstance();
    setupDebugMessenger();
    createSurface();
    pickPhysicalDevice();
    createLogicalDevice();
    createSwapchain();
    createImageViews();
    createRenderPass();
    createDescriptorSetLayout();
    createGraphicsPipeline();
    createCommandPool();
    createDepthResources();
    createFramebuffers();
    createDescriptorPool();   // camera UBO pool + texture (sampler) pool
    createRenderContext();    // owns the shared default texture + shader
    createGeometry();         // objects build their own meshes in their constructors
    createUniformBuffers();
    createDescriptorSets();   // set 0: camera UBO per frame
    createRaytracer();
    createCommandBuffers();
    createSyncObjects();
}

void Graphics::update(float /*deltaTime*/) {
    // Scene objects are static for now. Per-object animation would go here.
}

void Graphics::waitIdle() {
    vkDeviceWaitIdle(device);
}

void Graphics::cycleRenderMode() {
    currentRenderMode = static_cast<RenderMode>(
        (static_cast<int>(currentRenderMode) + 1) % 4);
}

int Graphics::pickObject(const Ray& ray) const {
    int   best     = -1;
    float bestDist = 1e30f;
    for (size_t i = 0; i < objects.size(); ++i) {
        float dist = 0.0f;
        if (objects[i]->intersect(ray, dist) && dist < bestDist) {
            bestDist = dist;
            best     = static_cast<int>(i);
        }
    }
    return best;
}

// ============================================================================
//  Rendering
// ============================================================================
void Graphics::updateUniformBuffer(uint32_t frame) {
    UniformBufferObject ubo{};
    ubo.view = cam.view();
    float aspect = swapExtent.height == 0 ? 1.0f
                 : static_cast<float>(swapExtent.width) / static_cast<float>(swapExtent.height);
    ubo.proj = vmath::perspective(vmath::radians(cam.fovDegrees), aspect, 0.1f, 100.0f);
    std::memcpy(uniformBuffersMapped[frame], &ubo, sizeof(ubo));
}

void Graphics::recordCommandBuffer(VkCommandBuffer cmd, uint32_t imageIndex) {
    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    check(vkBeginCommandBuffer(cmd, &begin), "vkBeginCommandBuffer");

    std::array<VkClearValue, 2> clears{};
    clears[0].color        = {{clearColor.r, clearColor.g, clearColor.b, clearColor.a}};
    clears[1].depthStencil = {1.0f, 0};

    VkRenderPassBeginInfo rp{};
    rp.sType             = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rp.renderPass        = renderPass;
    rp.framebuffer       = framebuffers[imageIndex];
    rp.renderArea.extent = swapExtent;
    rp.clearValueCount   = static_cast<uint32_t>(clears.size());
    rp.pClearValues      = clears.data();
    vkCmdBeginRenderPass(cmd, &rp, VK_SUBPASS_CONTENTS_INLINE);

    VkViewport viewport{};
    viewport.width    = static_cast<float>(swapExtent.width);
    viewport.height   = static_cast<float>(swapExtent.height);
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(cmd, 0, 1, &viewport);
    VkRect2D scissor{{0, 0}, swapExtent};
    vkCmdSetScissor(cmd, 0, 1, &scissor);

    if (currentRenderMode == RenderMode::Raytrace) {
        // Fullscreen sphere raytracer: one triangle covers the screen.
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, rtPipeline);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, rtPipelineLayout, 0, 1,
                                &rtDescriptorSets[currentFrame], 0, nullptr);
        vkCmdDraw(cmd, 3, 1, 0, 0);
    } else {
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 0, 1,
                            &descriptorSets[currentFrame], 0, nullptr);

    // Environment cube: filled behind everything (depth write off, depth = far).
    if (skyboxEnabled && skyboxMesh.indexCount > 0) {
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, skyboxPipeline);
        VkDeviceSize offset = 0;
        vkCmdBindVertexBuffers(cmd, 0, 1, &skyboxMesh.vertexBuffer, &offset);
        vkCmdBindIndexBuffer(cmd, skyboxMesh.indexBuffer, 0, VK_INDEX_TYPE_UINT32);
        vkCmdDrawIndexed(cmd, skyboxMesh.indexCount, 1, 0, 0, 0);
    }

    // Draw every scene object; each binds its own shader + texture.
    auto drawObjects = [&](bool wireframe) {
        for (const auto& obj : objects)
            obj->draw(cmd, pipelineLayout, wireframe);
    };
    switch (currentRenderMode) {
        case RenderMode::Solid:          drawObjects(false); break;
        case RenderMode::WireframeOnly:  drawObjects(true); break;
        case RenderMode::SolidWireframe: drawObjects(false); drawObjects(true); break;
        default: break;
    }

    // Highlight the selected object with a yellow wireframe overlay.
    if (selectedIndex >= 0 && selectedIndex < static_cast<int>(objects.size())) {
        const auto& obj = objects[selectedIndex];
        if (obj->shader)  obj->shader->bind(cmd, true);
        if (obj->texture) obj->texture->bind(cmd, pipelineLayout, 1);
        PushConstants pc{};
        pc.model = obj->modelMatrix();
        pc.color = vmath::vec4(1.0f, 1.0f, 0.0f, 1.0f);
        vkCmdPushConstants(cmd, pipelineLayout,
                           VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                           0, sizeof(pc), &pc);
        const Mesh& m = obj->mesh();
        VkDeviceSize offset = 0;
        vkCmdBindVertexBuffers(cmd, 0, 1, &m.vertexBuffer, &offset);
        vkCmdBindIndexBuffer(cmd, m.indexBuffer, 0, VK_INDEX_TYPE_UINT32);
        vkCmdDrawIndexed(cmd, m.indexCount, 1, 0, 0, 0);
    }
    }

    // Overlay the ImGui UI on top of the scene, inside the same render pass.
    if (uiRenderCallback)
        uiRenderCallback(cmd);

    vkCmdEndRenderPass(cmd);
    check(vkEndCommandBuffer(cmd), "vkEndCommandBuffer");
}

void Graphics::drawFrame() {
    vkWaitForFences(device, 1, &inFlightFences[currentFrame], VK_TRUE, UINT64_MAX);

    uint32_t imageIndex = 0;
    VkResult acquire = vkAcquireNextImageKHR(device, swapchain, UINT64_MAX,
                                             imageAvailableSemaphores[currentFrame],
                                             VK_NULL_HANDLE, &imageIndex);
    if (acquire == VK_ERROR_OUT_OF_DATE_KHR) { recreateSwapchain(); return; }
    if (acquire != VK_SUCCESS && acquire != VK_SUBOPTIMAL_KHR)
        throw std::runtime_error("vkAcquireNextImageKHR failed");

    updateUniformBuffer(currentFrame);
    if (currentRenderMode == RenderMode::Raytrace)
        updateRaytraceUBO(currentFrame);

    vkResetFences(device, 1, &inFlightFences[currentFrame]);
    vkResetCommandBuffer(commandBuffers[currentFrame], 0);
    recordCommandBuffer(commandBuffers[currentFrame], imageIndex);

    VkSemaphore waitSem[]   = {imageAvailableSemaphores[currentFrame]};
    VkSemaphore signalSem[] = {renderFinishedSemaphores[imageIndex]};
    VkPipelineStageFlags waitStages[] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};

    VkSubmitInfo submit{};
    submit.sType                = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit.waitSemaphoreCount   = 1;
    submit.pWaitSemaphores      = waitSem;
    submit.pWaitDstStageMask    = waitStages;
    submit.commandBufferCount   = 1;
    submit.pCommandBuffers      = &commandBuffers[currentFrame];
    submit.signalSemaphoreCount = 1;
    submit.pSignalSemaphores    = signalSem;
    check(vkQueueSubmit(graphicsQueue, 1, &submit, inFlightFences[currentFrame]), "vkQueueSubmit");

    VkPresentInfoKHR present{};
    present.sType              = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    present.waitSemaphoreCount = 1;
    present.pWaitSemaphores    = signalSem;
    present.swapchainCount     = 1;
    present.pSwapchains        = &swapchain;
    present.pImageIndices      = &imageIndex;

    VkResult result = vkQueuePresentKHR(presentQueue, &present);
    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR || framebufferResized) {
        framebufferResized = false;
        recreateSwapchain();
    } else if (result != VK_SUCCESS) {
        throw std::runtime_error("vkQueuePresentKHR failed");
    }

    currentFrame = (currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
}

// ============================================================================
//  Cleanup
// ============================================================================
void Graphics::cleanup() {
    cleanupSwapchain();

    // Scene objects own their mesh/texture/shader references; dropping them frees
    // per-object GPU resources (via RenderContext / Texture). Resetting the
    // context then frees the shared default texture + shader it owns.
    objects.clear();
    if (renderContext) renderContext->destroyMesh(skyboxMesh);
    renderContext.reset();

    for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
        vkDestroyBuffer(device, uniformBuffers[i], nullptr);
        vkFreeMemory(device, uniformBuffersMemory[i], nullptr);
    }
    vkDestroyDescriptorPool(device, descriptorPool, nullptr);
    vkDestroyDescriptorPool(device, texturePool, nullptr);
    vkDestroyDescriptorSetLayout(device, descriptorSetLayout, nullptr);
    vkDestroyDescriptorSetLayout(device, textureSetLayout, nullptr);

    vkDestroyPipeline(device, skyboxPipeline, nullptr);
    vkDestroyPipelineLayout(device, pipelineLayout, nullptr);

    // Raytracer resources.
    for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
        vkDestroyBuffer(device, rtUniformBuffers[i], nullptr);
        vkFreeMemory(device, rtUniformMemory[i], nullptr);
    }
    vkDestroyPipeline(device, rtPipeline, nullptr);
    vkDestroyPipelineLayout(device, rtPipelineLayout, nullptr);
    vkDestroyDescriptorPool(device, rtDescriptorPool, nullptr);
    vkDestroyDescriptorSetLayout(device, rtSetLayout, nullptr);

    vkDestroyRenderPass(device, renderPass, nullptr);

    for (auto s : imageAvailableSemaphores) vkDestroySemaphore(device, s, nullptr);
    for (auto s : renderFinishedSemaphores) vkDestroySemaphore(device, s, nullptr);
    for (auto f : inFlightFences)           vkDestroyFence(device, f, nullptr);

    vkDestroyCommandPool(device, commandPool, nullptr);
    vkDestroyDevice(device, nullptr);
    if (kEnableValidation) DestroyDebugUtilsMessengerEXT(vkInstance, debugMessenger, nullptr);
    vkDestroySurfaceKHR(vkInstance, surface, nullptr);
    vkDestroyInstance(vkInstance, nullptr);
}
