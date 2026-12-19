#pragma once
// -----------------------------------------------------------------------------
// Debug names and command labels (VK_EXT_debug_utils). Names show up in
// validation messages; names and labels both show up in RenderDoc. Everything is
// a no-op when the extension is not enabled, which is the case in Release.
// -----------------------------------------------------------------------------
#include <vulkan/vulkan.h>

#include <cstdint>
#include <string>

namespace vkdebug {

// Loads the extension entry points. Call once, after creating an instance with
// VK_EXT_debug_utils enabled.
void init(VkInstance instance);

// Maps a handle type to its VkObjectType. Left undefined for unlisted types, so
// naming one is a compile error instead of a wrong tag.
template <typename Handle> struct ObjectType;

#define VKDEBUG_OBJECT_TYPE(Handle, Type) \
    template <> struct ObjectType<Handle> { static constexpr VkObjectType value = Type; }
VKDEBUG_OBJECT_TYPE(VkQueue,               VK_OBJECT_TYPE_QUEUE);
VKDEBUG_OBJECT_TYPE(VkSemaphore,           VK_OBJECT_TYPE_SEMAPHORE);
VKDEBUG_OBJECT_TYPE(VkCommandBuffer,       VK_OBJECT_TYPE_COMMAND_BUFFER);
VKDEBUG_OBJECT_TYPE(VkFence,               VK_OBJECT_TYPE_FENCE);
VKDEBUG_OBJECT_TYPE(VkDeviceMemory,        VK_OBJECT_TYPE_DEVICE_MEMORY);
VKDEBUG_OBJECT_TYPE(VkBuffer,              VK_OBJECT_TYPE_BUFFER);
VKDEBUG_OBJECT_TYPE(VkImage,               VK_OBJECT_TYPE_IMAGE);
VKDEBUG_OBJECT_TYPE(VkImageView,           VK_OBJECT_TYPE_IMAGE_VIEW);
VKDEBUG_OBJECT_TYPE(VkPipelineLayout,      VK_OBJECT_TYPE_PIPELINE_LAYOUT);
VKDEBUG_OBJECT_TYPE(VkRenderPass,          VK_OBJECT_TYPE_RENDER_PASS);
VKDEBUG_OBJECT_TYPE(VkPipeline,            VK_OBJECT_TYPE_PIPELINE);
VKDEBUG_OBJECT_TYPE(VkDescriptorSetLayout, VK_OBJECT_TYPE_DESCRIPTOR_SET_LAYOUT);
VKDEBUG_OBJECT_TYPE(VkSampler,             VK_OBJECT_TYPE_SAMPLER);
VKDEBUG_OBJECT_TYPE(VkDescriptorPool,      VK_OBJECT_TYPE_DESCRIPTOR_POOL);
VKDEBUG_OBJECT_TYPE(VkDescriptorSet,       VK_OBJECT_TYPE_DESCRIPTOR_SET);
VKDEBUG_OBJECT_TYPE(VkFramebuffer,         VK_OBJECT_TYPE_FRAMEBUFFER);
VKDEBUG_OBJECT_TYPE(VkCommandPool,         VK_OBJECT_TYPE_COMMAND_POOL);
VKDEBUG_OBJECT_TYPE(VkSwapchainKHR,        VK_OBJECT_TYPE_SWAPCHAIN_KHR);
#undef VKDEBUG_OBJECT_TYPE

void setNameRaw(VkDevice device, VkObjectType type, uint64_t handle, const std::string& name);

template <typename Handle>
void setName(VkDevice device, Handle handle, const std::string& name) {
    setNameRaw(device, ObjectType<Handle>::value, reinterpret_cast<uint64_t>(handle), name);
}

// Groups the commands recorded during its lifetime under one label.
class ScopedLabel {
public:
    ScopedLabel(VkCommandBuffer cmd, const char* name);
    ~ScopedLabel();

    ScopedLabel(const ScopedLabel&)            = delete;
    ScopedLabel& operator=(const ScopedLabel&) = delete;

private:
    VkCommandBuffer cmd_;
};

} // namespace vkdebug
