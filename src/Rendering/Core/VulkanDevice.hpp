#pragma once
// -----------------------------------------------------------------------------
// VulkanDevice: the single owner of the Vulkan "device stack" - instance, debug
// messenger, surface, physical + logical device, queues and the graphics command
// pool. It also provides the low-level allocation helpers everything else needs.
// Single Responsibility: device lifetime and raw memory/resource allocation.
// -----------------------------------------------------------------------------
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <cstdint>
#include <string>
#include <vector>

class VulkanDevice {
public:
    explicit VulkanDevice(GLFWwindow* window);
    ~VulkanDevice();

    VulkanDevice(const VulkanDevice&)            = delete;
    VulkanDevice& operator=(const VulkanDevice&) = delete;

    VkInstance       instance()       const { return instance_; }
    VkSurfaceKHR     surface()        const { return surface_; }
    VkPhysicalDevice physicalDevice() const { return physical_; }
    VkDevice         handle()         const { return device_; }
    VkQueue          graphicsQueue()  const { return graphicsQueue_; }
    VkQueue          presentQueue()   const { return presentQueue_; }
    uint32_t         graphicsFamily() const { return graphicsFamily_; }
    uint32_t         presentFamily()  const { return presentFamily_; }
    VkCommandPool    commandPool()    const { return commandPool_; }

    void waitIdle() const;

    // ---- allocation helpers ----
    // `name` labels the resource in validation messages and RenderDoc.
    uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags props) const;
    VkFormat findDepthFormat() const;

    void createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags props,
                      VkBuffer& buffer, VkDeviceMemory& memory, const std::string& name) const;
    void createImage(uint32_t width, uint32_t height, VkFormat format, VkImageTiling tiling,
                     VkImageUsageFlags usage, VkMemoryPropertyFlags props,
                     VkImage& image, VkDeviceMemory& memory, const std::string& name) const;
    VkImageView createImageView(VkImage image, VkFormat format, VkImageAspectFlags aspect,
                                const std::string& name) const;

    // Creates a shader module from a SPIR-V blob; the caller destroys it.
    VkShaderModule createShaderModule(const std::vector<char>& code) const;

private:
    void createInstance();
    void setupDebugMessenger();
    void createSurface(GLFWwindow* window);
    void pickPhysicalDevice();
    void createLogicalDevice();
    void createCommandPool();

    VkInstance               instance_       = VK_NULL_HANDLE;
    VkDebugUtilsMessengerEXT debugMessenger_ = VK_NULL_HANDLE;
    VkSurfaceKHR             surface_        = VK_NULL_HANDLE;
    VkPhysicalDevice         physical_       = VK_NULL_HANDLE;
    VkDevice                 device_         = VK_NULL_HANDLE;
    VkQueue                  graphicsQueue_  = VK_NULL_HANDLE;
    VkQueue                  presentQueue_   = VK_NULL_HANDLE;
    uint32_t                 graphicsFamily_ = 0;
    uint32_t                 presentFamily_  = 0;
    VkCommandPool            commandPool_    = VK_NULL_HANDLE;
};
