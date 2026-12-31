#pragma once
// -----------------------------------------------------------------------------
// Renderer: composes the rendering subsystems and drives one frame - acquire,
// record, submit, present. It delegates every specialised job (device,
// swapchain, descriptors, sky, scene draws, raytracing) to a dedicated class
// and therefore contains no Vulkan setup code of its own.
// -----------------------------------------------------------------------------
#include "CameraUniformBuffer.hpp"
#include "DeletionQueue.hpp"
#include "DescriptorAllocator.hpp"
#include "FrameResources.hpp"
#include "GpuTimer.hpp"
#include "IRenderBackend.hpp"
#include "RaytraceRenderer.hpp"
#include "RenderContext.hpp"
#include "RenderTypes.hpp"
#include "SceneObjectRenderer.hpp"
#include "ScenePipelineLayout.hpp"
#include "SkyboxRenderer.hpp"
#include "Swapchain.hpp"
#include "UploadContext.hpp"
#include "VulkanDevice.hpp"

#include <functional>
#include <memory>
#include <vector>

class Scene;

class Renderer : public IRenderBackend {
public:
    explicit Renderer(GLFWwindow* window);
    ~Renderer() override;

    Renderer(const Renderer&)            = delete;
    Renderer& operator=(const Renderer&) = delete;

    // Resource factory the scene layer builds its objects with.
    RenderContext& context() { return *context_; }

    void drawFrame(const FrameView& view, const Scene& scene, RenderMode mode);

    void onResize() { framebufferResized_ = true; }
    void waitIdle() const { device_.waitIdle(); }

    // GPU time per pass, see GpuTimer::timings().
    const std::vector<GpuTiming>& gpuTimings() const { return gpuTimer_.timings(); }

    float aspectRatio() const { return swapchain_.aspectRatio(); }

    void setClearColor(float r, float g, float b) { clearColor_ = {r, g, b, 1.0f}; }
    void setSkyboxEnabled(bool on) { skybox_.setEnabled(on); }
    bool skyboxEnabled() const { return skybox_.enabled(); }

    // Invoked while rendering is active so the UI draws on top of the scene.
    void setUiCallback(std::function<void(VkCommandBuffer)> cb) { uiCallback_ = std::move(cb); }

    // ---- IRenderBackend ----
    VkInstance       instance()            const override { return device_.instance(); }
    VkPhysicalDevice physicalDevice()      const override { return device_.physicalDevice(); }
    VkDevice         device()              const override { return device_.handle(); }
    VkQueue          graphicsQueue()       const override { return device_.graphicsQueue(); }
    uint32_t         graphicsQueueFamily() const override { return device_.graphicsFamily(); }
    uint32_t         swapImageCount()      const override { return swapchain_.imageCount(); }

    RenderTargetFormats targetFormats() const override { return swapchain_.formats(); }

private:
    // Rebuilds the swapchain and everything that depends on its image count.
    void recreateSwapchain();
    // Prepare the frame's images, clear them and start drawing / finish drawing
    // and hand the image over for presentation.
    void beginRendering(VkCommandBuffer cmd, uint32_t imageIndex) const;
    void endRendering(VkCommandBuffer cmd, uint32_t imageIndex) const;
    void recordCommandBuffer(VkCommandBuffer cmd, uint32_t imageIndex,
                             const Scene& scene, RenderMode mode);
    void recordFrame(VkCommandBuffer cmd, uint32_t imageIndex, const Scene& scene,
                     RenderMode mode);

    // Destroyed bottom to top: the queue must outlive everything that pushes to it,
    // and the allocator must outlive the queue, which gives sets back to it.
    VulkanDevice                   device_;
    DescriptorAllocator            descriptors_;
    DeletionQueue                  deletionQueue_;
    UploadContext                  uploads_;
    Swapchain                      swapchain_;
    CameraUniformBuffer            cameraUniforms_;
    ScenePipelineLayout            pipelineLayout_;
    std::unique_ptr<RenderContext> context_;
    SkyboxRenderer                 skybox_;
    SceneObjectRenderer            sceneRenderer_;
    RaytraceRenderer               raytracer_;
    FrameResources                 frames_;
    GpuTimer                       gpuTimer_;

    std::function<void(VkCommandBuffer)> uiCallback_;
    vmath::vec4 clearColor_{0.05f, 0.06f, 0.1f, 1.0f};
    uint32_t    currentFrame_       = 0;
    bool        framebufferResized_ = false;
};
