#pragma once
// -----------------------------------------------------------------------------
// Swapchain: owns the presentation chain and everything sized by it - swap
// images and views, the depth attachment, the render pass and the framebuffers.
// Single Responsibility: "where a frame is drawn to".
// -----------------------------------------------------------------------------
#include "VulkanDevice.hpp"

#include <cstdint>
#include <vector>

class Swapchain {
public:
    Swapchain(const VulkanDevice& device, GLFWwindow* window);
    ~Swapchain();

    Swapchain(const Swapchain&)            = delete;
    Swapchain& operator=(const Swapchain&) = delete;

    // Rebuilds every size-dependent resource (blocks while minimized).
    void recreate();

    VkSwapchainKHR handle()      const { return swapchain_; }
    VkRenderPass   renderPass()  const { return renderPass_; }
    VkExtent2D     extent()      const { return extent_; }
    uint32_t       imageCount()  const { return static_cast<uint32_t>(images_.size()); }
    VkFramebuffer  framebuffer(uint32_t index) const { return framebuffers_[index]; }

    float aspectRatio() const {
        return extent_.height == 0 ? 1.0f
             : static_cast<float>(extent_.width) / static_cast<float>(extent_.height);
    }

private:
    void createSwapchain();
    void createImageViews();
    void createRenderPass();
    void createDepthResources();
    void createFramebuffers();
    void destroySizeDependentResources();

    const VulkanDevice& device_;
    GLFWwindow*         window_ = nullptr;

    VkSwapchainKHR             swapchain_ = VK_NULL_HANDLE;
    std::vector<VkImage>       images_;
    std::vector<VkImageView>   imageViews_;
    std::vector<VkFramebuffer> framebuffers_;
    VkFormat                   format_{};
    VkExtent2D                 extent_{};

    VkRenderPass   renderPass_  = VK_NULL_HANDLE;
    VkImage        depthImage_  = VK_NULL_HANDLE;
    VkDeviceMemory depthMemory_ = VK_NULL_HANDLE;
    VkImageView    depthView_   = VK_NULL_HANDLE;
    VkFormat       depthFormat_{};
};
