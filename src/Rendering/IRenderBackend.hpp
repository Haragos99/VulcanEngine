#pragma once
// -----------------------------------------------------------------------------
// IRenderBackend: the narrow set of Vulkan handles an external subsystem (the
// ImGui panel) needs in order to draw into the engine's frame.
// Interface Segregation + Dependency Inversion: the UI depends on this instead
// of the concrete Renderer.
// -----------------------------------------------------------------------------
#include "RenderTargetFormats.hpp"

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
    virtual uint32_t         swapImageCount()      const = 0;

    virtual RenderTargetFormats targetFormats() const = 0;
};
