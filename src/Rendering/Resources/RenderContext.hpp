#pragma once
// -----------------------------------------------------------------------------
// RenderContext: the GPU resource factory handed to scene objects so they can
// build their own mesh/texture/shader without knowing anything about the
// Renderer. Single Responsibility: creating and releasing per-object GPU
// resources (Dependency Inversion for the whole Scene layer).
// -----------------------------------------------------------------------------
#include <memory>
#include <string>
#include <vulkan/vulkan.h>

#include "Mesh.hpp"
#include "ShaderLibrary.hpp"
#include "Vertex.hpp" // MeshData

class Texture;
class Shader;
class VulkanDevice;
class TextureDescriptorPool;

class RenderContext {
public:
    RenderContext(const VulkanDevice& device, const TextureDescriptorPool& texturePool,
                  const RenderTargetFormats& formats, VkPipelineLayout pipelineLayout);
    ~RenderContext();

    RenderContext(const RenderContext&)            = delete;
    RenderContext& operator=(const RenderContext&) = delete;

    // Upload a mesh to the GPU / free it again. `name` labels its buffers.
    Mesh createMesh(const MeshData& data, const std::string& name) const;
    void destroyMesh(Mesh& mesh) const;

    // Solid-color texture already wired to the engine's texture set layout.
    std::shared_ptr<Texture> createSolidColorTexture(float r, float g, float b, float a) const;

    // Shared, cached shader pipelines (e.g. "shader.vert.spv" or "mesh.vert.spv").
    ShaderLibrary& shaders() { return shaders_; }

    // Blocks until the GPU is idle; required before uploading while frames fly.
    void waitIdle() const;

    // Defaults every object adopts unless it asks for something else.
    std::shared_ptr<Texture> defaultTexture;
    std::shared_ptr<Shader>  defaultShader;

private:
    void uploadDeviceLocal(const void* data, VkDeviceSize size, VkBufferUsageFlags usage,
                           VkBuffer& buffer, VkDeviceMemory& mem,
                           const std::string& name) const;
    VkCommandBuffer beginSingleTime() const;
    void            endSingleTime(VkCommandBuffer cmd) const;

    const VulkanDevice&          device_;
    const TextureDescriptorPool& texturePool_;
    ShaderLibrary                shaders_;
};
