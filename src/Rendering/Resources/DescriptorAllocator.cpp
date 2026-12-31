#include "DescriptorAllocator.hpp"
#include "DebugUtils.hpp"
#include "VulkanUtils.hpp"

#include <algorithm>
#include <array>

using namespace vkutil;

namespace {

constexpr uint32_t kMaxPoolSets = 1024;

// Descriptors a pool holds per set it can allocate. Only an average: a pool that
// runs out of one type counts as full and the next one is used.
struct PoolRatio {
    VkDescriptorType type;
    uint32_t         perSet;
};
constexpr std::array<PoolRatio, 3> kPoolRatios = {{
    {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,         1},
    {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 2},
    {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,         4},
}};

void writeBuffer(VkDevice device, VkDescriptorSet set, uint32_t binding, VkDescriptorType type,
                 VkBuffer buffer, VkDeviceSize size) {
    const VkDescriptorBufferInfo info{buffer, 0, size};
    VkWriteDescriptorSet write{};
    write.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet          = set;
    write.dstBinding      = binding;
    write.descriptorType  = type;
    write.descriptorCount = 1;
    write.pBufferInfo     = &info;
    vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
}

} // namespace

DescriptorAllocator::~DescriptorAllocator() {
    for (VkDescriptorPool pool : pools_)
        vkDestroyDescriptorPool(device_.handle(), pool, nullptr);
}

DescriptorSet DescriptorAllocator::allocate(VkDescriptorSetLayout layout,
                                            const std::string& name) {
    VkDescriptorSetAllocateInfo info{};
    info.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    info.descriptorSetCount = 1;
    info.pSetLayouts        = &layout;

    DescriptorSet set;
    const auto tryPool = [&](VkDescriptorPool pool) {
        info.descriptorPool   = pool;
        const VkResult result = vkAllocateDescriptorSets(device_.handle(), &info, &set.handle);
        if (result == VK_ERROR_OUT_OF_POOL_MEMORY || result == VK_ERROR_FRAGMENTED_POOL)
            return false;
        check(result, "vkAllocateDescriptorSets");
        set.pool = pool;
        return true;
    };

    // Newest first: it is the most likely to have room. Older pools get room
    // again when their sets are freed.
    if (!std::any_of(pools_.rbegin(), pools_.rend(), tryPool)) {
        addPool();
        if (!tryPool(pools_.back()))
            throw std::runtime_error("Descriptor set \"" + name + "\" does not fit in an empty pool");
    }
    vkdebug::setName(device_.handle(), set.handle, name);
    return set;
}

void DescriptorAllocator::free(DescriptorSet& set) {
    if (set.handle) vkFreeDescriptorSets(device_.handle(), set.pool, 1, &set.handle);
    set = DescriptorSet{};
}

void DescriptorAllocator::addPool() {
    std::array<VkDescriptorPoolSize, kPoolRatios.size()> sizes{};
    for (size_t i = 0; i < sizes.size(); ++i)
        sizes[i] = {kPoolRatios[i].type, kPoolRatios[i].perSet * nextPoolSets_};

    VkDescriptorPoolCreateInfo info{};
    info.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    info.flags         = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT; // free sets one by one
    info.maxSets       = nextPoolSets_;
    info.poolSizeCount = static_cast<uint32_t>(sizes.size());
    info.pPoolSizes    = sizes.data();

    VkDescriptorPool pool = VK_NULL_HANDLE;
    check(vkCreateDescriptorPool(device_.handle(), &info, nullptr, &pool),
          "vkCreateDescriptorPool");
    vkdebug::setName(device_.handle(), pool, "Descriptor pool " + std::to_string(pools_.size()));
    pools_.push_back(pool);

    // Doubling keeps the number of pools, and so the search in allocate(), small.
    nextPoolSets_ = std::min(nextPoolSets_ * 2, kMaxPoolSets);
}

VkDescriptorSetLayout createSetLayout(VkDevice device,
                                      std::initializer_list<DescriptorBinding> bindings,
                                      const std::string& name) {
    std::vector<VkDescriptorSetLayoutBinding> vkBindings;
    vkBindings.reserve(bindings.size());
    for (const DescriptorBinding& b : bindings)
        vkBindings.push_back({b.binding, b.type, 1, b.stages, nullptr});

    VkDescriptorSetLayoutCreateInfo info{};
    info.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    info.bindingCount = static_cast<uint32_t>(vkBindings.size());
    info.pBindings    = vkBindings.data();

    VkDescriptorSetLayout layout = VK_NULL_HANDLE;
    check(vkCreateDescriptorSetLayout(device, &info, nullptr, &layout), name.c_str());
    vkdebug::setName(device, layout, name);
    return layout;
}

void writeUniformBuffer(VkDevice device, VkDescriptorSet set, uint32_t binding, VkBuffer buffer,
                        VkDeviceSize size) {
    writeBuffer(device, set, binding, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, buffer, size);
}

void writeStorageBuffer(VkDevice device, VkDescriptorSet set, uint32_t binding, VkBuffer buffer,
                        VkDeviceSize size) {
    writeBuffer(device, set, binding, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, buffer, size);
}

void writeTexture(VkDevice device, VkDescriptorSet set, uint32_t binding, VkImageView view,
                  VkSampler sampler) {
    const VkDescriptorImageInfo info{sampler, view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkWriteDescriptorSet write{};
    write.sType           = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet          = set;
    write.dstBinding      = binding;
    write.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write.descriptorCount = 1;
    write.pImageInfo      = &info;
    vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
}
