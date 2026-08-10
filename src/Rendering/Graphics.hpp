#pragma once
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include "Math.hpp"
#include "Camera.hpp"
#include "Vertex.hpp"
#include "SceneObject.hpp"

#include <vector>
#include <memory>
#include <cstdint>
#include <string>
#include <functional>

// Camera data shared by every object in a frame.
struct UniformBufferObject {
    alignas(16) vmath::mat4 view;
    alignas(16) vmath::mat4 proj;
};

// Per-object data pushed for each draw call.
struct PushConstants {
    alignas(16) vmath::mat4 model;
    alignas(16) vmath::vec4 color;
};

// How the scene is rasterized (mirrors DirectXEngine RenderMode).
enum class RenderMode {
    Solid,
    WireframeOnly,
    SolidWireframe,
    Raytrace
};

// Data for the fullscreen sphere raytracer (mirrors DirectXEngine Raytracer).
struct RaytraceUBO {
    alignas(16) vmath::mat4 invViewProj;
    alignas(16) vmath::vec4 camPos;
    alignas(16) vmath::vec4 spheres[16]; // xyz = center, w = radius
    alignas(16) int32_t     count;
};

// ----------------------------------------------------------------------------
//  Graphics: owns the Vulkan device, swapchain, pipelines and the scene.
//  Mirrors the DirectXEngine Graphics class. The window is borrowed (created
//  and owned by WindowApp); the Engine drives Update()/DrawFrame() each frame.
// ----------------------------------------------------------------------------
class Graphics {
public:
    Graphics(GLFWwindow* window, uint32_t width, uint32_t height);
    ~Graphics();

    Graphics(const Graphics&)            = delete;
    Graphics& operator=(const Graphics&) = delete;

    void update(float deltaTime);
    void drawFrame();
    void waitIdle();
    // Flag a pending swapchain recreation (called by the Engine on window resize).
    void onResize() { framebufferResized = true; }

    Camera&       camera()       { return cam; }
    const Camera& camera() const { return cam; }

    std::vector<std::unique_ptr<SceneObject>>&       sceneObjects()       { return objects; }
    const std::vector<std::unique_ptr<SceneObject>>& sceneObjects() const { return objects; }

    void setClearColor(float r, float g, float b) { clearColor = {r, g, b, 1.0f}; }
    void cycleRenderMode();
    RenderMode renderMode() const { return currentRenderMode; }

    // Selection / picking (mirrors DirectXEngine PickObject / SetSelectedObject).
    // Returns the index of the nearest object hit by the ray, or -1 for none.
    int  pickObject(const Ray& ray) const;
    void setSelectedIndex(int index) { selectedIndex = index; }
    int  selected() const { return selectedIndex; }

    // Load an .obj file at runtime and add it to the scene (mirrors ImportModel).
    bool importModel(const std::string& path);
    void setSkyboxEnabled(bool on) { skyboxEnabled = on; }
    bool skyboxOn() const { return skyboxEnabled; }

    // ImGui hooks (implemented in CP2): render UI draw data inside the pass.
    VkInstance       instance()       const { return vkInstance; }
    VkPhysicalDevice physicalGpu()    const { return physicalDevice; }
    VkDevice         logicalDevice()  const { return device; }
    VkQueue          graphicsQueueHandle() const { return graphicsQueue; }
    uint32_t         graphicsFamilyIndex() const { return graphicsFamily; }
    VkRenderPass     renderPassHandle() const { return renderPass; }
    uint32_t         swapImageCount()  const { return static_cast<uint32_t>(swapImages.size()); }
    static const int MAX_FRAMES_IN_FLIGHT = 2;

    // Optional per-frame UI callback: invoked while recording the render pass so
    // the UI is drawn on top of the scene. Set by the Engine.
    std::function<void(VkCommandBuffer)> uiRenderCallback;

private:
    // ---- borrowed window ----
    GLFWwindow* window = nullptr;
    uint32_t    width  = 1280;
    uint32_t    height = 720;
    bool        framebufferResized = false;

    Camera cam;
    vmath::vec4 clearColor{0.05f, 0.06f, 0.1f, 1.0f};
    RenderMode  currentRenderMode = RenderMode::Solid;
    int         selectedIndex     = -1;

    // ---- core Vulkan ----
    VkInstance               vkInstance     = VK_NULL_HANDLE;
    VkDebugUtilsMessengerEXT debugMessenger = VK_NULL_HANDLE;
    VkSurfaceKHR             surface        = VK_NULL_HANDLE;
    VkPhysicalDevice         physicalDevice = VK_NULL_HANDLE;
    VkDevice                 device         = VK_NULL_HANDLE;
    VkQueue                  graphicsQueue  = VK_NULL_HANDLE;
    VkQueue                  presentQueue   = VK_NULL_HANDLE;
    uint32_t                 graphicsFamily = 0;
    uint32_t                 presentFamily  = 0;

    // ---- swapchain ----
    VkSwapchainKHR             swapchain = VK_NULL_HANDLE;
    std::vector<VkImage>       swapImages;
    VkFormat                   swapFormat{};
    VkExtent2D                 swapExtent{};
    std::vector<VkImageView>   swapImageViews;
    std::vector<VkFramebuffer> framebuffers;

    // ---- pipeline ----
    VkRenderPass          renderPass          = VK_NULL_HANDLE;
    VkDescriptorSetLayout descriptorSetLayout = VK_NULL_HANDLE; // set 0: camera UBO
    VkDescriptorSetLayout textureSetLayout    = VK_NULL_HANDLE; // set 1: image sampler
    VkPipelineLayout      pipelineLayout      = VK_NULL_HANDLE;
    VkPipeline            skyboxPipeline      = VK_NULL_HANDLE;

    // ---- raytracer (fullscreen render mode) ----
    VkDescriptorSetLayout        rtSetLayout      = VK_NULL_HANDLE;
    VkPipelineLayout             rtPipelineLayout = VK_NULL_HANDLE;
    VkPipeline                   rtPipeline       = VK_NULL_HANDLE;
    VkDescriptorPool             rtDescriptorPool = VK_NULL_HANDLE;
    std::vector<VkDescriptorSet> rtDescriptorSets;
    std::vector<VkBuffer>        rtUniformBuffers;
    std::vector<VkDeviceMemory>  rtUniformMemory;
    std::vector<void*>           rtUniformMapped;

    VkCommandPool commandPool = VK_NULL_HANDLE;

    // ---- depth ----
    VkImage        depthImage  = VK_NULL_HANDLE;
    VkDeviceMemory depthMemory = VK_NULL_HANDLE;
    VkImageView    depthView   = VK_NULL_HANDLE;
    VkFormat       depthFormat{};

    // ---- textures / descriptors ----
    // Texture GPU resources live in the Texture class; the shared defaults live
    // in the RenderContext. Graphics only owns the pool + layout used to
    // allocate texture descriptor sets.
    VkDescriptorPool texturePool = VK_NULL_HANDLE;

    // ---- geometry ----
    // Primitive meshes are owned by the SceneObjects that create them (via the
    // RenderContext). Graphics keeps only the engine-level skybox mesh.
    Mesh skyboxMesh;
    bool skyboxEnabled = true;

    // Device/upload context handed to scene objects; it owns the shared default
    // texture + shader that objects adopt.
    std::unique_ptr<RenderContext> renderContext;

    std::vector<std::unique_ptr<SceneObject>> objects;

    // ---- per-frame uniforms & sync ----
    std::vector<VkBuffer>       uniformBuffers;
    std::vector<VkDeviceMemory> uniformBuffersMemory;
    std::vector<void*>          uniformBuffersMapped;

    VkDescriptorPool             descriptorPool = VK_NULL_HANDLE;
    std::vector<VkDescriptorSet> descriptorSets;

    std::vector<VkCommandBuffer> commandBuffers;
    std::vector<VkSemaphore>     imageAvailableSemaphores;
    std::vector<VkSemaphore>     renderFinishedSemaphores;
    std::vector<VkFence>         inFlightFences;
    uint32_t                     currentFrame = 0;

    // ---- setup ----
    void initVulkan();
    void cleanup();
    void createInstance();
    void setupDebugMessenger();
    void createSurface();
    void pickPhysicalDevice();
    void createLogicalDevice();
    void createSwapchain();
    void createImageViews();
    void createRenderPass();
    void createDescriptorSetLayout();
    void createGraphicsPipeline();
    void createSkyboxPipeline();
    void createRaytracer();
    void updateRaytraceUBO(uint32_t frame);
    void createCommandPool();
    void createDepthResources();
    void createFramebuffers();
    void createRenderContext();
    void createGeometry();
    void createUniformBuffers();
    void createDescriptorPool();
    void createDescriptorSets();
    void createCommandBuffers();
    void createSyncObjects();

    void recreateSwapchain();
    void cleanupSwapchain();

    // ---- per-frame ----
    void recordCommandBuffer(VkCommandBuffer cmd, uint32_t imageIndex);
    void updateUniformBuffer(uint32_t frame);

    // ---- helpers ----
    VkShaderModule createShaderModule(const std::vector<char>& code);
    uint32_t       findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags props);
    void           createBuffer(VkDeviceSize size, VkBufferUsageFlags usage,
                                VkMemoryPropertyFlags props, VkBuffer& buffer, VkDeviceMemory& mem);
    void           createImage(uint32_t w, uint32_t h, VkFormat format, VkImageTiling tiling,
                               VkImageUsageFlags usage, VkMemoryPropertyFlags props,
                               VkImage& image, VkDeviceMemory& mem);
    VkImageView    createImageView(VkImage image, VkFormat format, VkImageAspectFlags aspect);
    VkFormat       findDepthFormat();
};
