#pragma once
// -----------------------------------------------------------------------------
// RenderContext: the "device + upload" context handed to scene objects so they
// can create their own GPU resources in their constructors (mirrors the
// DirectXEngine device/context passed to every Object3D). Also carries the
// shared default Texture and Shader that objects adopt by default.
// -----------------------------------------------------------------------------
#include <vulkan/vulkan.h>
#include <memory>

#include "Vertex.hpp" // Mesh, MeshData

class Texture;
class Shader;

class RenderContext {
public:
    RenderContext(VkDevice device, VkPhysicalDevice physical, VkCommandPool pool, VkQueue queue,
                  VkDescriptorPool texturePool, VkDescriptorSetLayout textureSetLayout,
                  VkRenderPass renderPass, VkPipelineLayout pipelineLayout);

    // Upload a mesh to the GPU / free it again.
    Mesh createMesh(const MeshData& data) const;
    void destroyMesh(Mesh& mesh) const;

    VkDevice device() const { return device_; }

    // Shared defaults every object adopts (a scene object can replace them).
    std::shared_ptr<Texture> defaultTexture;
    std::shared_ptr<Shader>  defaultShader;

private:
    uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags props) const;
    void     createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags props,
                          VkBuffer& buffer, VkDeviceMemory& mem) const;
    void     uploadDeviceLocal(const void* data, VkDeviceSize size, VkBufferUsageFlags usage,
                               VkBuffer& buffer, VkDeviceMemory& mem) const;
    VkCommandBuffer beginSingleTime() const;
    void            endSingleTime(VkCommandBuffer cmd) const;

    VkDevice         device_   = VK_NULL_HANDLE;
    VkPhysicalDevice physical_ = VK_NULL_HANDLE;
    VkCommandPool    pool_     = VK_NULL_HANDLE;
    VkQueue          queue_    = VK_NULL_HANDLE;
};
