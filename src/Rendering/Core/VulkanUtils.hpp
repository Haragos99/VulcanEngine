#pragma once
// -----------------------------------------------------------------------------
// Small Vulkan helpers shared across the Graphics translation units.
// -----------------------------------------------------------------------------
#include "AssetPaths.hpp"

#include <vulkan/vulkan.h>
#include <cstdint>
#include <vector>
#include <string>
#include <stdexcept>
#include <fstream>
#include <filesystem>

namespace vkutil {

// The Vulkan version the engine is written against. A GPU must support it, and
// the instance and every library that asks (ImGui) must be told the same one.
inline constexpr uint32_t kApiVersion = VK_API_VERSION_1_3;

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

// Reads a compiled shader by file name, e.g. "mesh.vert.spv".
inline std::vector<char> readShader(const std::string& name) {
    const std::filesystem::path path = AssetPaths::shader(name);
    std::ifstream file(path, std::ios::ate | std::ios::binary);
    if (!file.is_open())
        throw std::runtime_error("Failed to open shader \"" + name +
                                 "\" in the shaders folder next to the executable");
    std::vector<char> buffer(static_cast<size_t>(file.tellg()));
    file.seekg(0);
    file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
    return buffer;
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
