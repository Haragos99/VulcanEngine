#pragma once
// -----------------------------------------------------------------------------
// IRenderBackend: the narrow set of Vulkan handles an external subsystem (the
// ImGui panel) needs in order to attach itself to the engine's render pass.
// Interface Segregation + Dependency Inversion: the UI depends on this instead
// of the concrete Renderer.
// -----------------------------------------------------------------------------
#include <vulkan/vulkan.h>
#include <cstdint>

class IRenderBackend {
public:
    virtual ~IRenderBackend() = default;

    virtual VkInstance       instance()            const = 0;
    virtual VkPhysicalDevice physicalDevice()      const = 0;
    virtual VkDevice         device()              const = 0;
    virtual VkQueue          graphicsQueue()       const = 0;
    virtual uint32_t         graphicsQueueFamily() const = 0;
    virtual VkRenderPass     renderPass()          const = 0;
    virtual uint32_t         swapImageCount()      const = 0;
};
