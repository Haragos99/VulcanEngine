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

class DeletionQueue;
class DescriptorAllocator;
class Texture;
class Shader;
class VulkanDevice;
class ScenePipelineLayout;
class UploadContext;

class RenderContext {
public:
    RenderContext(const VulkanDevice& device, DeletionQueue& deletionQueue,
                  UploadContext& uploads, DescriptorAllocator& descriptors,
                  const RenderTargetFormats& formats, const ScenePipelineLayout& pipelineLayout);
    ~RenderContext();

    RenderContext(const RenderContext&)            = delete;
    RenderContext& operator=(const RenderContext&) = delete;

    // Creates a mesh whose data is copied at the start of the next frame, so this
    // is safe while frames are in flight. `name` labels its buffers.
    Mesh createMesh(const MeshData& data, const std::string& name) const;
    // Empties `mesh` now; its buffers are freed once no frame in flight uses them.
    void destroyMesh(Mesh& mesh) const;

    // Solid-color texture already wired to the engine's texture set layout.
    std::shared_ptr<Texture> createSolidColorTexture(float r, float g, float b, float a) const;

    // Shared, cached shader pipelines (e.g. "shader.vert.spv" or "mesh.vert.spv").
    ShaderLibrary& shaders() { return shaders_; }

    // Defaults every object adopts unless it asks for something else.
    std::shared_ptr<Texture> defaultTexture;
    std::shared_ptr<Shader>  defaultShader;

private:
    GpuBuffer createFilledBuffer(const void* data, VkDeviceSize size, VkBufferUsageFlags usage,
                                 const std::string& name) const;

    const VulkanDevice&   device_;
    DeletionQueue&        deletionQueue_;
    UploadContext&        uploads_;
    DescriptorAllocator&  descriptors_;
    VkDescriptorSetLayout textureSetLayout_;
    ShaderLibrary         shaders_;
};
