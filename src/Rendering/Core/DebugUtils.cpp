#include "DebugUtils.hpp"

namespace vkdebug {
namespace {
PFN_vkSetDebugUtilsObjectNameEXT pfnSetName    = nullptr;
PFN_vkCmdBeginDebugUtilsLabelEXT pfnBeginLabel = nullptr;
PFN_vkCmdEndDebugUtilsLabelEXT   pfnEndLabel   = nullptr;
} // namespace

void init(VkInstance instance) {
    pfnSetName = reinterpret_cast<PFN_vkSetDebugUtilsObjectNameEXT>(
        vkGetInstanceProcAddr(instance, "vkSetDebugUtilsObjectNameEXT"));
    pfnBeginLabel = reinterpret_cast<PFN_vkCmdBeginDebugUtilsLabelEXT>(
        vkGetInstanceProcAddr(instance, "vkCmdBeginDebugUtilsLabelEXT"));
    pfnEndLabel = reinterpret_cast<PFN_vkCmdEndDebugUtilsLabelEXT>(
        vkGetInstanceProcAddr(instance, "vkCmdEndDebugUtilsLabelEXT"));
}

void setNameRaw(VkDevice device, VkObjectType type, uint64_t handle, const std::string& name) {
    if (!pfnSetName || handle == 0) return;
    VkDebugUtilsObjectNameInfoEXT info{};
    info.sType        = VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT;
    info.objectType   = type;
    info.objectHandle = handle;
    info.pObjectName  = name.c_str();
    pfnSetName(device, &info);
}

ScopedLabel::ScopedLabel(VkCommandBuffer cmd, const char* name) : cmd_(cmd) {
    if (!pfnBeginLabel) return;
    VkDebugUtilsLabelEXT label{};
    label.sType      = VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT;
    label.pLabelName = name;
    pfnBeginLabel(cmd_, &label);
}

ScopedLabel::~ScopedLabel() {
    if (pfnEndLabel) pfnEndLabel(cmd_);
}

} // namespace vkdebug
