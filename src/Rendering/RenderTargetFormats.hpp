#pragma once
// -----------------------------------------------------------------------------
// RenderTargetFormats: the image formats a pipeline draws into. With dynamic
// rendering this is all a pipeline knows about its target, so one pipeline works
// for the swapchain and for any offscreen image of the same formats.
// -----------------------------------------------------------------------------
#include <vulkan/vulkan.h>

struct RenderTargetFormats {
    VkFormat color = VK_FORMAT_UNDEFINED;
    VkFormat depth = VK_FORMAT_UNDEFINED;

    // Chain into VkGraphicsPipelineCreateInfo::pNext. The result points at
    // `color`, so this object must outlive its use.
    VkPipelineRenderingCreateInfo pipelineInfo() const {
        VkPipelineRenderingCreateInfo info{};
        info.sType                   = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
        info.colorAttachmentCount    = 1;
        info.pColorAttachmentFormats = &color;
        info.depthAttachmentFormat   = depth;
        return info;
    }
};
