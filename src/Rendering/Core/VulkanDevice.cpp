#include "VulkanDevice.hpp"
#include "DebugUtils.hpp"
#include "VulkanUtils.hpp"

#include <cstring>
#include <iostream>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>

using namespace vkutil;

namespace {
VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT severity,
    VkDebugUtilsMessageTypeFlagsEXT,
    const VkDebugUtilsMessengerCallbackDataEXT* data, void*) {
    if (severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT)
        std::cerr << "[Vulkan] " << data->pMessage << std::endl;
    return VK_FALSE;
}

VkDebugUtilsMessengerCreateInfoEXT makeDebugInfo() {
    VkDebugUtilsMessengerCreateInfoEXT ci{};
    ci.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    ci.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                         VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    ci.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                     VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                     VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    ci.pfnUserCallback = debugCallback;
    return ci;
}

// Layer settings are an extension of the validation layer itself, not the driver.
bool validationLayerSupports(const char* extension) {
    uint32_t count = 0;
    vkEnumerateInstanceExtensionProperties(kValidationLayers[0], &count, nullptr);
    std::vector<VkExtensionProperties> available(count);
    vkEnumerateInstanceExtensionProperties(kValidationLayers[0], &count, available.data());
    for (const auto& e : available)
        if (std::strcmp(extension, e.extensionName) == 0) return true;
    return false;
}

constexpr uint32_t kVendorNvidia = 0x10DE; // PCI vendor ID

// What the engine needs from a GPU, or nothing if the GPU cannot run it.
struct QueueFamilies {
    uint32_t graphics = 0;
    uint32_t present  = 0;
};

std::optional<QueueFamilies> findQueueFamilies(VkPhysicalDevice gpu, VkSurfaceKHR surface) {
    uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(gpu, &count, nullptr);
    std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(gpu, &count, families.data());

    std::optional<uint32_t> graphics, present;
    for (uint32_t i = 0; i < count; ++i) {
        const bool canDraw = (families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0;
        VkBool32 canPresent = VK_FALSE;
        check(vkGetPhysicalDeviceSurfaceSupportKHR(gpu, i, surface, &canPresent),
              "vkGetPhysicalDeviceSurfaceSupportKHR");

        // One family for both keeps swap images exclusive to a single queue.
        if (canDraw && canPresent) return QueueFamilies{i, i};
        if (canDraw && !graphics)   graphics = i;
        if (canPresent && !present) present  = i;
    }
    if (!graphics || !present) return std::nullopt;
    return QueueFamilies{*graphics, *present};
}

bool supportsDeviceExtensions(VkPhysicalDevice gpu) {
    uint32_t count = 0;
    vkEnumerateDeviceExtensionProperties(gpu, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> available(count);
    vkEnumerateDeviceExtensionProperties(gpu, nullptr, &count, available.data());

    std::set<std::string> missing(kDeviceExtensions.begin(), kDeviceExtensions.end());
    for (const auto& e : available) missing.erase(e.extensionName);
    return missing.empty();
}

// The feature structs the engine queries and enables, chained through pNext.
// The chain points into itself, so it cannot be copied.
struct DeviceFeatures {
    VkPhysicalDeviceFeatures2        core{};
    VkPhysicalDeviceVulkan13Features v13{};

    DeviceFeatures() {
        core.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        core.pNext = &v13;
        v13.sType  = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
    }
    DeviceFeatures(const DeviceFeatures&)            = delete;
    DeviceFeatures& operator=(const DeviceFeatures&) = delete;
};

// Names everything the GPU lacks; empty means it can run the engine.
std::string findMissingSupport(VkPhysicalDevice gpu, const VkPhysicalDeviceProperties& props) {
    // The 1.3 feature struct may only be queried on a 1.3 device.
    if (props.apiVersion < kApiVersion) return "Vulkan 1.3";

    DeviceFeatures supported;
    vkGetPhysicalDeviceFeatures2(gpu, &supported.core);

    std::string missing;
    const auto require = [&missing](VkBool32 has, const char* name) {
        if (has) return;
        if (!missing.empty()) missing += ", ";
        missing += name;
    };
    require(supported.core.features.fillModeNonSolid, "fillModeNonSolid");
    require(supported.v13.dynamicRendering, "dynamicRendering");
    require(supported.v13.synchronization2, "synchronization2");
    require(supportsDeviceExtensions(gpu), VK_KHR_SWAPCHAIN_EXTENSION_NAME);
    return missing;
}

// Higher wins: NVIDIA first, then any discrete GPU, then whatever is left.
int scoreDevice(const VkPhysicalDeviceProperties& props) {
    int score = 0;
    if (props.vendorID == kVendorNvidia)                          score += 2;
    if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) score += 1;
    return score;
}
} // namespace

VulkanDevice::VulkanDevice(GLFWwindow* window) {
    createInstance();
    setupDebugMessenger();
    createSurface(window);
    pickPhysicalDevice();
    createLogicalDevice();
    createCommandPool();
}

VulkanDevice::~VulkanDevice() {
    if (commandPool_) vkDestroyCommandPool(device_, commandPool_, nullptr);
    if (device_)      vkDestroyDevice(device_, nullptr);
    if (kEnableValidation && debugMessenger_)
        DestroyDebugUtilsMessengerEXT(instance_, debugMessenger_, nullptr);
    if (surface_)  vkDestroySurfaceKHR(instance_, surface_, nullptr);
    if (instance_) vkDestroyInstance(instance_, nullptr);
}

void VulkanDevice::waitIdle() const {
    vkDeviceWaitIdle(device_);
}

// ============================================================================
//  Setup
// ============================================================================
void VulkanDevice::createInstance() {
    if (kEnableValidation) {
        uint32_t count = 0;
        vkEnumerateInstanceLayerProperties(&count, nullptr);
        std::vector<VkLayerProperties> available(count);
        vkEnumerateInstanceLayerProperties(&count, available.data());
        for (const char* wanted : kValidationLayers) {
            bool found = false;
            for (const auto& l : available)
                if (std::strcmp(wanted, l.layerName) == 0) { found = true; break; }
            if (!found)
                throw std::runtime_error("Validation layer not available: " + std::string(wanted));
        }
    }

    VkApplicationInfo app{};
    app.sType              = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.pApplicationName   = "Vulcan 3D Engine";
    app.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    app.pEngineName        = "Vulcan";
    app.engineVersion      = VK_MAKE_VERSION(1, 0, 0);
    app.apiVersion         = kApiVersion;

    uint32_t glfwCount = 0;
    const char** glfwExt = glfwGetRequiredInstanceExtensions(&glfwCount);
    std::vector<const char*> extensions(glfwExt, glfwExt + glfwCount);
    bool syncValidation = false;
    if (kEnableValidation) {
        extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
        syncValidation = validationLayerSupports(VK_EXT_LAYER_SETTINGS_EXTENSION_NAME);
        if (syncValidation)
            extensions.push_back(VK_EXT_LAYER_SETTINGS_EXTENSION_NAME);
        else
            std::cerr << "[Vulkan] Warning: the validation layer is too old for "
                         "synchronization validation" << std::endl;
    }

    VkInstanceCreateInfo ci{};
    ci.sType                   = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    ci.pApplicationInfo        = &app;
    ci.enabledExtensionCount   = static_cast<uint32_t>(extensions.size());
    ci.ppEnabledExtensionNames = extensions.data();

    // Off by default in the layer: reports missing or wrong barriers.
    const VkBool32 enabled = VK_TRUE;
    VkLayerSettingEXT syncSetting{};
    syncSetting.pLayerName   = kValidationLayers[0];
    syncSetting.pSettingName = "validate_sync";
    syncSetting.type         = VK_LAYER_SETTING_TYPE_BOOL32_EXT;
    syncSetting.valueCount   = 1;
    syncSetting.pValues      = &enabled;
    VkLayerSettingsCreateInfoEXT layerSettings{};
    layerSettings.sType        = VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT;
    layerSettings.settingCount = 1;
    layerSettings.pSettings    = &syncSetting;

    VkDebugUtilsMessengerCreateInfoEXT dbg = makeDebugInfo();
    if (kEnableValidation) {
        ci.enabledLayerCount   = static_cast<uint32_t>(kValidationLayers.size());
        ci.ppEnabledLayerNames = kValidationLayers.data();
        ci.pNext               = &dbg;
        if (syncValidation) dbg.pNext = &layerSettings;
    }

    check(vkCreateInstance(&ci, nullptr, &instance_), "vkCreateInstance");
    if (kEnableValidation) vkdebug::init(instance_);
}

void VulkanDevice::setupDebugMessenger() {
    if (!kEnableValidation) return;
    VkDebugUtilsMessengerCreateInfoEXT ci = makeDebugInfo();
    CreateDebugUtilsMessengerEXT(instance_, &ci, nullptr, &debugMessenger_);
}

void VulkanDevice::createSurface(GLFWwindow* window) {
    check(glfwCreateWindowSurface(instance_, window, nullptr, &surface_),
          "glfwCreateWindowSurface");
}

void VulkanDevice::pickPhysicalDevice() {
    uint32_t count = 0;
    vkEnumeratePhysicalDevices(instance_, &count, nullptr);
    if (count == 0) throw std::runtime_error("No Vulkan-capable GPU found");
    std::vector<VkPhysicalDevice> devices(count);
    vkEnumeratePhysicalDevices(instance_, &count, devices.data());

    // Enumeration order is up to the loader, so score every usable GPU instead
    // of taking the first: this must not land on an integrated adapter.
    VkPhysicalDeviceProperties chosen{};
    int bestScore = -1;
    for (VkPhysicalDevice gpu : devices) {
        VkPhysicalDeviceProperties props{};
        vkGetPhysicalDeviceProperties(gpu, &props);

        const auto families = findQueueFamilies(gpu, surface_);
        std::string missing = findMissingSupport(gpu, props);
        if (!families) missing += missing.empty() ? "a present queue" : ", a present queue";

        const bool usable = missing.empty();
        std::cout << "[Vulkan] Found GPU: " << props.deviceName;
        if (!usable) std::cout << " (unsuitable, lacks " << missing << ")";
        std::cout << std::endl;
        if (!usable || scoreDevice(props) <= bestScore) continue;

        bestScore       = scoreDevice(props);
        chosen          = props;
        physical_       = gpu;
        graphicsFamily_ = families->graphics;
        presentFamily_  = families->present;
    }
    if (physical_ == VK_NULL_HANDLE) throw std::runtime_error("No suitable GPU found");

    std::cout << "[Vulkan] Using GPU: " << chosen.deviceName << " (Vulkan "
              << VK_API_VERSION_MAJOR(chosen.apiVersion) << '.'
              << VK_API_VERSION_MINOR(chosen.apiVersion) << '.'
              << VK_API_VERSION_PATCH(chosen.apiVersion) << ")" << std::endl;
    if (chosen.vendorID != kVendorNvidia)
        std::cerr << "[Vulkan] Warning: no usable NVIDIA GPU found, using the one above"
                  << std::endl;
}

void VulkanDevice::createLogicalDevice() {
    std::set<uint32_t> uniqueFamilies = {graphicsFamily_, presentFamily_};
    std::vector<VkDeviceQueueCreateInfo> queueInfos;
    float priority = 1.0f;
    for (uint32_t fam : uniqueFamilies) {
        VkDeviceQueueCreateInfo q{};
        q.sType            = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        q.queueFamilyIndex = fam;
        q.queueCount       = 1;
        q.pQueuePriorities = &priority;
        queueInfos.push_back(q);
    }

    // Supported is not the same as enabled: using a feature left off here is a
    // validation error. pickPhysicalDevice already checked each one.
    DeviceFeatures features;
    features.core.features.fillModeNonSolid = VK_TRUE; // wireframe (RenderMode)
    features.v13.dynamicRendering           = VK_TRUE; // rendering without render passes
    features.v13.synchronization2           = VK_TRUE; // clearer barriers and submits

    VkDeviceCreateInfo ci{};
    ci.sType                   = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    ci.queueCreateInfoCount    = static_cast<uint32_t>(queueInfos.size());
    ci.pQueueCreateInfos       = queueInfos.data();
    ci.pNext                   = &features.core; // replaces pEnabledFeatures
    ci.enabledExtensionCount   = static_cast<uint32_t>(kDeviceExtensions.size());
    ci.ppEnabledExtensionNames = kDeviceExtensions.data();

    check(vkCreateDevice(physical_, &ci, nullptr, &device_), "vkCreateDevice");
    vkGetDeviceQueue(device_, graphicsFamily_, 0, &graphicsQueue_);
    vkGetDeviceQueue(device_, presentFamily_, 0, &presentQueue_);
    vkdebug::setName(device_, graphicsQueue_, "Graphics queue");
    if (presentQueue_ != graphicsQueue_)
        vkdebug::setName(device_, presentQueue_, "Present queue");
}

void VulkanDevice::createCommandPool() {
    VkCommandPoolCreateInfo ci{};
    ci.sType            = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    ci.flags            = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    ci.queueFamilyIndex = graphicsFamily_;
    check(vkCreateCommandPool(device_, &ci, nullptr, &commandPool_), "vkCreateCommandPool");
    vkdebug::setName(device_, commandPool_, "Graphics command pool");
}

// ============================================================================
//  Allocation helpers
// ============================================================================
uint32_t VulkanDevice::findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags props) const {
    VkPhysicalDeviceMemoryProperties mem{};
    vkGetPhysicalDeviceMemoryProperties(physical_, &mem);
    for (uint32_t i = 0; i < mem.memoryTypeCount; ++i)
        if ((typeFilter & (1 << i)) && (mem.memoryTypes[i].propertyFlags & props) == props)
            return i;
    throw std::runtime_error("No suitable memory type");
}

VkFormat VulkanDevice::findDepthFormat() const {
    // Depth only, as nothing uses stencil. Vulkan guarantees one of these two.
    const VkFormat candidates[] = {VK_FORMAT_D32_SFLOAT, VK_FORMAT_X8_D24_UNORM_PACK32};
    for (VkFormat f : candidates) {
        VkFormatProperties props{};
        vkGetPhysicalDeviceFormatProperties(physical_, f, &props);
        if (props.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT)
            return f;
    }
    throw std::runtime_error("No supported depth format");
}

void VulkanDevice::createBuffer(VkDeviceSize size, VkBufferUsageFlags usage,
                                VkMemoryPropertyFlags props,
                                VkBuffer& buffer, VkDeviceMemory& memory,
                                const std::string& name) const {
    VkBufferCreateInfo bi{};
    bi.sType       = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bi.size        = size;
    bi.usage       = usage;
    bi.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    check(vkCreateBuffer(device_, &bi, nullptr, &buffer), "vkCreateBuffer");

    VkMemoryRequirements req{};
    vkGetBufferMemoryRequirements(device_, buffer, &req);
    VkMemoryAllocateInfo ai{};
    ai.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    ai.allocationSize  = req.size;
    ai.memoryTypeIndex = findMemoryType(req.memoryTypeBits, props);
    check(vkAllocateMemory(device_, &ai, nullptr, &memory), "vkAllocateMemory");
    vkBindBufferMemory(device_, buffer, memory, 0);
    vkdebug::setName(device_, buffer, name);
    vkdebug::setName(device_, memory, name + " memory");
}

void VulkanDevice::createImage(uint32_t width, uint32_t height, VkFormat format,
                               VkImageTiling tiling, VkImageUsageFlags usage,
                               VkMemoryPropertyFlags props,
                               VkImage& image, VkDeviceMemory& memory,
                               const std::string& name) const {
    VkImageCreateInfo ci{};
    ci.sType         = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    ci.imageType     = VK_IMAGE_TYPE_2D;
    ci.extent        = {width, height, 1};
    ci.mipLevels     = 1;
    ci.arrayLayers   = 1;
    ci.format        = format;
    ci.tiling        = tiling;
    ci.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    ci.usage         = usage;
    ci.samples       = VK_SAMPLE_COUNT_1_BIT;
    ci.sharingMode   = VK_SHARING_MODE_EXCLUSIVE;
    check(vkCreateImage(device_, &ci, nullptr, &image), "vkCreateImage");

    VkMemoryRequirements req{};
    vkGetImageMemoryRequirements(device_, image, &req);
    VkMemoryAllocateInfo ai{};
    ai.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    ai.allocationSize  = req.size;
    ai.memoryTypeIndex = findMemoryType(req.memoryTypeBits, props);
    check(vkAllocateMemory(device_, &ai, nullptr, &memory), "vkAllocateMemory(image)");
    vkBindImageMemory(device_, image, memory, 0);
    vkdebug::setName(device_, image, name);
    vkdebug::setName(device_, memory, name + " memory");
}

VkImageView VulkanDevice::createImageView(VkImage image, VkFormat format,
                                          VkImageAspectFlags aspect,
                                          const std::string& name) const {
    VkImageViewCreateInfo ci{};
    ci.sType                           = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    ci.image                           = image;
    ci.viewType                        = VK_IMAGE_VIEW_TYPE_2D;
    ci.format                          = format;
    ci.subresourceRange.aspectMask     = aspect;
    ci.subresourceRange.baseMipLevel   = 0;
    ci.subresourceRange.levelCount     = 1;
    ci.subresourceRange.baseArrayLayer = 0;
    ci.subresourceRange.layerCount     = 1;
    VkImageView view = VK_NULL_HANDLE;
    check(vkCreateImageView(device_, &ci, nullptr, &view), "vkCreateImageView");
    vkdebug::setName(device_, view, name);
    return view;
}

VkShaderModule VulkanDevice::createShaderModule(const std::vector<char>& code) const {
    VkShaderModuleCreateInfo ci{};
    ci.sType    = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    ci.codeSize = code.size();
    ci.pCode    = reinterpret_cast<const uint32_t*>(code.data());
    VkShaderModule module = VK_NULL_HANDLE;
    check(vkCreateShaderModule(device_, &ci, nullptr, &module), "vkCreateShaderModule");
    return module;
}
