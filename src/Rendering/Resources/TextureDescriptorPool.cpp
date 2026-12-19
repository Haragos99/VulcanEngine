#include "TextureDescriptorPool.hpp"
#include "DebugUtils.hpp"
#include "VulkanUtils.hpp"

using namespace vkutil;

TextureDescriptorPool::TextureDescriptorPool(const VulkanDevice& device, uint32_t maxTextures)
    : device_(device) {
    VkDescriptorSetLayoutBinding samplerBinding{};
    samplerBinding.binding         = 0;
    samplerBinding.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    samplerBinding.descriptorCount = 1;
    samplerBinding.stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutCreateInfo lci{};
    lci.sType        = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    lci.bindingCount = 1;
    lci.pBindings    = &samplerBinding;
    check(vkCreateDescriptorSetLayout(device_.handle(), &lci, nullptr, &layout_),
          "vkCreateDescriptorSetLayout(texture)");
    vkdebug::setName(device_.handle(), layout_, "Texture set layout");

    VkDescriptorPoolSize size{};
    size.type            = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    size.descriptorCount = maxTextures;

    VkDescriptorPoolCreateInfo pci{};
    pci.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    pci.poolSizeCount = 1;
    pci.pPoolSizes    = &size;
    pci.maxSets       = maxTextures;
    check(vkCreateDescriptorPool(device_.handle(), &pci, nullptr, &pool_),
          "vkCreateDescriptorPool(texture)");
    vkdebug::setName(device_.handle(), pool_, "Texture descriptor pool");
}

TextureDescriptorPool::~TextureDescriptorPool() {
    if (pool_)   vkDestroyDescriptorPool(device_.handle(), pool_, nullptr);
    if (layout_) vkDestroyDescriptorSetLayout(device_.handle(), layout_, nullptr);
}
