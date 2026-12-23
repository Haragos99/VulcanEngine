#include "Swapchain.hpp"
#include "DebugUtils.hpp"
#include "VulkanUtils.hpp"

#include <algorithm>
#include <limits>

using namespace vkutil;

Swapchain::Swapchain(const VulkanDevice& device, GLFWwindow* window)
    : device_(device), window_(window), depthFormat_(device.findDepthFormat()) {
    createSwapchain();
    createImageViews();
    createDepthResources();
}

Swapchain::~Swapchain() {
    destroySizeDependentResources();
}

void Swapchain::recreate() {
    int w = 0, h = 0;
    glfwGetFramebufferSize(window_, &w, &h);
    while (w == 0 || h == 0) { // minimized
        glfwGetFramebufferSize(window_, &w, &h);
        glfwWaitEvents();
    }
    device_.waitIdle();

    destroySizeDependentResources();

    createSwapchain();
    createImageViews();
    createDepthResources();
}

void Swapchain::destroySizeDependentResources() {
    VkDevice dev = device_.handle();
    if (depthView_)   vkDestroyImageView(dev, depthView_, nullptr);
    if (depthImage_)  vkDestroyImage(dev, depthImage_, nullptr);
    if (depthMemory_) vkFreeMemory(dev, depthMemory_, nullptr);
    depthView_ = VK_NULL_HANDLE; depthImage_ = VK_NULL_HANDLE; depthMemory_ = VK_NULL_HANDLE;

    for (auto view : imageViews_) vkDestroyImageView(dev, view, nullptr);
    imageViews_.clear();

    if (swapchain_) vkDestroySwapchainKHR(dev, swapchain_, nullptr);
    swapchain_ = VK_NULL_HANDLE;
}

void Swapchain::createSwapchain() {
    VkPhysicalDevice gpu = device_.physicalDevice();
    VkSurfaceKHR surface = device_.surface();

    VkSurfaceCapabilitiesKHR caps{};
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(gpu, surface, &caps);

    uint32_t fmtCount = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(gpu, surface, &fmtCount, nullptr);
    std::vector<VkSurfaceFormatKHR> formats(fmtCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(gpu, surface, &fmtCount, formats.data());

    VkSurfaceFormatKHR chosen = formats[0];
    for (const auto& f : formats)
        if (f.format == VK_FORMAT_B8G8R8A8_SRGB &&
            f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) { chosen = f; break; }

    uint32_t pmCount = 0;
    vkGetPhysicalDeviceSurfacePresentModesKHR(gpu, surface, &pmCount, nullptr);
    std::vector<VkPresentModeKHR> modes(pmCount);
    vkGetPhysicalDeviceSurfacePresentModesKHR(gpu, surface, &pmCount, modes.data());
    VkPresentModeKHR present = VK_PRESENT_MODE_FIFO_KHR;
    for (auto m : modes)
        if (m == VK_PRESENT_MODE_MAILBOX_KHR) { present = m; break; }

    VkExtent2D extent = caps.currentExtent;
    if (caps.currentExtent.width == std::numeric_limits<uint32_t>::max()) {
        int w = 0, h = 0;
        glfwGetFramebufferSize(window_, &w, &h);
        extent.width  = std::clamp(static_cast<uint32_t>(w), caps.minImageExtent.width,  caps.maxImageExtent.width);
        extent.height = std::clamp(static_cast<uint32_t>(h), caps.minImageExtent.height, caps.maxImageExtent.height);
    }

    uint32_t imageCount = caps.minImageCount + 1;
    if (caps.maxImageCount > 0 && imageCount > caps.maxImageCount)
        imageCount = caps.maxImageCount;

    VkSwapchainCreateInfoKHR ci{};
    ci.sType            = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    ci.surface          = surface;
    ci.minImageCount    = imageCount;
    ci.imageFormat      = chosen.format;
    ci.imageColorSpace  = chosen.colorSpace;
    ci.imageExtent      = extent;
    ci.imageArrayLayers = 1;
    ci.imageUsage       = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    ci.preTransform     = caps.currentTransform;
    ci.compositeAlpha   = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    ci.presentMode      = present;
    ci.clipped          = VK_TRUE;

    uint32_t families[] = {device_.graphicsFamily(), device_.presentFamily()};
    if (families[0] != families[1]) {
        ci.imageSharingMode      = VK_SHARING_MODE_CONCURRENT;
        ci.queueFamilyIndexCount = 2;
        ci.pQueueFamilyIndices   = families;
    } else {
        ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    }

    check(vkCreateSwapchainKHR(device_.handle(), &ci, nullptr, &swapchain_), "vkCreateSwapchainKHR");

    vkGetSwapchainImagesKHR(device_.handle(), swapchain_, &imageCount, nullptr);
    images_.resize(imageCount);
    vkGetSwapchainImagesKHR(device_.handle(), swapchain_, &imageCount, images_.data());
    vkdebug::setName(device_.handle(), swapchain_, "Swapchain");
    for (size_t i = 0; i < images_.size(); ++i)
        vkdebug::setName(device_.handle(), images_[i], "Swapchain image " + std::to_string(i));
    format_ = chosen.format;
    extent_ = extent;
}

void Swapchain::createImageViews() {
    imageViews_.resize(images_.size());
    for (size_t i = 0; i < images_.size(); ++i)
        imageViews_[i] = device_.createImageView(images_[i], format_, VK_IMAGE_ASPECT_COLOR_BIT,
                                                 "Swapchain view " + std::to_string(i));
}

void Swapchain::createDepthResources() {
    device_.createImage(extent_.width, extent_.height, depthFormat_, VK_IMAGE_TILING_OPTIMAL,
                        VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
                        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, depthImage_, depthMemory_,
                        "Depth buffer");
    depthView_ = device_.createImageView(depthImage_, depthFormat_, VK_IMAGE_ASPECT_DEPTH_BIT,
                                         "Depth buffer view");
}
