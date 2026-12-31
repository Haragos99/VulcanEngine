#include "ScenePipelineLayout.hpp"
#include "DebugUtils.hpp"
#include "DescriptorAllocator.hpp"
#include "RenderTypes.hpp"
#include "VulkanUtils.hpp"

#include <array>

using namespace vkutil;

ScenePipelineLayout::ScenePipelineLayout(const VulkanDevice& device,
                                         VkDescriptorSetLayout cameraSetLayout)
    : device_(device) {
    textureSetLayout_ = createSetLayout(
        device_.handle(),
        {{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT}},
        "Texture set layout");

    VkPushConstantRange pushRange{};
    pushRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    pushRange.offset     = 0;
    pushRange.size       = sizeof(PushConstants);

    std::array<VkDescriptorSetLayout, 2> setLayouts = {cameraSetLayout, textureSetLayout_};
    VkPipelineLayoutCreateInfo ci{};
    ci.sType                  = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    ci.setLayoutCount         = static_cast<uint32_t>(setLayouts.size());
    ci.pSetLayouts            = setLayouts.data();
    ci.pushConstantRangeCount = 1;
    ci.pPushConstantRanges    = &pushRange;
    check(vkCreatePipelineLayout(device_.handle(), &ci, nullptr, &layout_),
          "vkCreatePipelineLayout(scene)");
    vkdebug::setName(device_.handle(), layout_, "Scene pipeline layout");
}

ScenePipelineLayout::~ScenePipelineLayout() {
    if (layout_)           vkDestroyPipelineLayout(device_.handle(), layout_, nullptr);
    if (textureSetLayout_) vkDestroyDescriptorSetLayout(device_.handle(), textureSetLayout_, nullptr);
}
