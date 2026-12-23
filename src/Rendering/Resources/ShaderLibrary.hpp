#pragma once
// -----------------------------------------------------------------------------
// ShaderLibrary: creates and caches Shader pipelines by SPIR-V file pair, so
// several objects that use the same shader share one pipeline. Adding a new
// shader (e.g. the mesh shader used by imported models) needs no change here -
// callers just ask for a different file pair (Open/Closed).
// -----------------------------------------------------------------------------
#include "RenderTargetFormats.hpp"

#include <memory>
#include <string>
#include <unordered_map>
#include <vulkan/vulkan.h>

class Shader;

class ShaderLibrary {
public:
    ShaderLibrary(VkDevice device, const RenderTargetFormats& formats, VkPipelineLayout layout);
    ~ShaderLibrary();

    ShaderLibrary(const ShaderLibrary&)            = delete;
    ShaderLibrary& operator=(const ShaderLibrary&) = delete;

    std::shared_ptr<Shader> get(const std::string& vertSpv, const std::string& fragSpv);

private:
    VkDevice         device_     = VK_NULL_HANDLE;
    VkPipelineLayout layout_     = VK_NULL_HANDLE;
    RenderTargetFormats formats_;

    std::unordered_map<std::string, std::shared_ptr<Shader>> cache_;
};
