#include "ShaderLibrary.hpp"
#include "Shader.hpp"

ShaderLibrary::ShaderLibrary(VkDevice device, const RenderTargetFormats& formats,
                             VkPipelineLayout layout)
    : device_(device), formats_(formats), layout_(layout) {}

ShaderLibrary::~ShaderLibrary() = default;

std::shared_ptr<Shader> ShaderLibrary::get(const std::string& vertSpv, const std::string& fragSpv) {
    const std::string key = vertSpv + '|' + fragSpv;
    auto it = cache_.find(key);
    if (it != cache_.end())
        return it->second;

    auto shader = std::make_shared<Shader>();
    shader->load(device_, formats_, layout_, vertSpv, fragSpv);
    cache_.emplace(key, shader);
    return shader;
}
