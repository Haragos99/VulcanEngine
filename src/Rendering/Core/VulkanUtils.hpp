#pragma once
// -----------------------------------------------------------------------------
// Small Vulkan helpers shared across the Graphics translation units.
// -----------------------------------------------------------------------------
#include <vulkan/vulkan.h>
#include <vector>
#include <string>
#include <stdexcept>
#include <fstream>
#include <filesystem>

namespace vkutil {

inline const std::vector<const char*> kValidationLayers = { "VK_LAYER_KHRONOS_validation" };
inline const std::vector<const char*> kDeviceExtensions = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };

#ifdef NDEBUG
inline constexpr bool kEnableValidation = false;
#else
inline constexpr bool kEnableValidation = true;
#endif

inline void check(VkResult r, const char* what) {
    if (r != VK_SUCCESS)
        throw std::runtime_error(std::string("Vulkan error in ") + what);
}

// Read a whole binary file, trying a few base directories so the app runs both
// from the build folder and from next to the executable.
inline std::vector<char> readFile(const std::string& name) {
    namespace fs = std::filesystem;
    const std::vector<fs::path> candidates = {
        fs::path(name),
        fs::path("shaders") / fs::path(name).filename(),
        fs::path("..") / name,
    };
    for (const auto& p : candidates) {
        std::ifstream file(p, std::ios::ate | std::ios::binary);
        if (!file.is_open()) continue;
        size_t size = static_cast<size_t>(file.tellg());
        std::vector<char> buffer(size);
        file.seekg(0);
        file.read(buffer.data(), size);
        return buffer;
    }
    throw std::runtime_error("Failed to open shader file: " + name);
}

inline VkResult CreateDebugUtilsMessengerEXT(VkInstance instance,
                                             const VkDebugUtilsMessengerCreateInfoEXT* info,
                                             const VkAllocationCallbacks* alloc,
                                             VkDebugUtilsMessengerEXT* messenger) {
    auto fn = (PFN_vkCreateDebugUtilsMessengerEXT)
        vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT");
    return fn ? fn(instance, info, alloc, messenger) : VK_ERROR_EXTENSION_NOT_PRESENT;
}

inline void DestroyDebugUtilsMessengerEXT(VkInstance instance, VkDebugUtilsMessengerEXT messenger,
                                          const VkAllocationCallbacks* alloc) {
    auto fn = (PFN_vkDestroyDebugUtilsMessengerEXT)
        vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT");
    if (fn) fn(instance, messenger, alloc);
}

} // namespace vkutil
