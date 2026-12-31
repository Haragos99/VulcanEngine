#pragma once
// -----------------------------------------------------------------------------
// DescriptorAllocator: hands out descriptor sets of any layout. A Vulkan pool has
// a fixed size, so this adds another pool when the existing ones are full. Also
// holds the helpers that create set layouts and fill in sets.
// -----------------------------------------------------------------------------
#include "VulkanDevice.hpp"

#include <initializer_list>
#include <string>
#include <vector>

// A set and the pool it must be returned to.
struct DescriptorSet {
    VkDescriptorSet  handle = VK_NULL_HANDLE;
    VkDescriptorPool pool   = VK_NULL_HANDLE;
};

class DescriptorAllocator {
public:
    explicit DescriptorAllocator(const VulkanDevice& device) : device_(device) {}
    ~DescriptorAllocator(); // frees every set still allocated

    DescriptorAllocator(const DescriptorAllocator&)            = delete;
    DescriptorAllocator& operator=(const DescriptorAllocator&) = delete;

    DescriptorSet allocate(VkDescriptorSetLayout layout, const std::string& name);
    // Frees the set right away and empties `set`. If a frame in flight may still
    // use it, call this from the DeletionQueue.
    void free(DescriptorSet& set);

private:
    void addPool();

    const VulkanDevice&           device_;
    std::vector<VkDescriptorPool> pools_; // the newest is the largest
    uint32_t                      nextPoolSets_ = 64;
};

struct DescriptorBinding {
    uint32_t           binding;
    VkDescriptorType   type; // must be one DescriptorAllocator's pools hold
    VkShaderStageFlags stages;
};

// The caller destroys the layout.
VkDescriptorSetLayout createSetLayout(VkDevice device,
                                      std::initializer_list<DescriptorBinding> bindings,
                                      const std::string& name);

// Point a binding at a resource. No submitted frame may still be using the set.
void writeUniformBuffer(VkDevice device, VkDescriptorSet set, uint32_t binding, VkBuffer buffer,
                        VkDeviceSize size);
void writeStorageBuffer(VkDevice device, VkDescriptorSet set, uint32_t binding, VkBuffer buffer,
                        VkDeviceSize size);
// The image must be in SHADER_READ_ONLY_OPTIMAL when it is sampled.
void writeTexture(VkDevice device, VkDescriptorSet set, uint32_t binding, VkImageView view,
                  VkSampler sampler);
