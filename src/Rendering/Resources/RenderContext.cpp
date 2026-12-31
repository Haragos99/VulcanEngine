#include "RenderContext.hpp"
#include "DeletionQueue.hpp"
#include "DescriptorAllocator.hpp"
#include "ScenePipelineLayout.hpp"
#include "Shader.hpp"
#include "Texture.hpp"
#include "UploadContext.hpp"
#include "VulkanDevice.hpp"

RenderContext::RenderContext(const VulkanDevice& device, DeletionQueue& deletionQueue,
                             UploadContext& uploads, DescriptorAllocator& descriptors,
                             const RenderTargetFormats& formats,
                             const ScenePipelineLayout& pipelineLayout)
    : device_(device),
      deletionQueue_(deletionQueue),
      uploads_(uploads),
      descriptors_(descriptors),
      textureSetLayout_(pipelineLayout.textureSetLayout()),
      shaders_(device.handle(), formats, pipelineLayout.handle()) {
    defaultTexture = std::make_shared<Texture>(device_, deletionQueue_, "Checkerboard texture");
    defaultTexture->createCheckerboard(uploads_);
    defaultTexture->allocateDescriptor(descriptors_, textureSetLayout_);

    defaultShader = shaders_.get("shader.vert.spv", "shader.frag.spv");
}

RenderContext::~RenderContext() = default;

std::shared_ptr<Texture> RenderContext::createSolidColorTexture(float r, float g, float b,
                                                                float a) const {
    auto texture = std::make_shared<Texture>(device_, deletionQueue_, "Solid color texture");
    texture->createSolidColor(uploads_, r, g, b, a);
    texture->allocateDescriptor(descriptors_, textureSetLayout_);
    return texture;
}

GpuBuffer RenderContext::createFilledBuffer(const void* data, VkDeviceSize size,
                                            VkBufferUsageFlags usage,
                                            const std::string& name) const {
    const GpuBuffer buffer = device_.createBuffer(size, VK_BUFFER_USAGE_TRANSFER_DST_BIT | usage,
                                                  BufferMemory::DeviceLocal, name);
    uploads_.uploadBuffer(buffer, data, size, name);
    return buffer;
}

Mesh RenderContext::createMesh(const MeshData& data, const std::string& name) const {
    Mesh m;
    m.indexCount = static_cast<uint32_t>(data.indices.size());
    m.vertexBuffer = createFilledBuffer(data.vertices.data(),
                                        sizeof(Vertex) * data.vertices.size(),
                                        VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, name + " vertices");
    m.indexBuffer  = createFilledBuffer(data.indices.data(),
                                        sizeof(uint32_t) * data.indices.size(),
                                        VK_BUFFER_USAGE_INDEX_BUFFER_BIT, name + " indices");
    return m;
}

void RenderContext::destroyMesh(Mesh& mesh) const {
    if (!mesh.vertexBuffer.handle) return;
    deletionQueue_.push([&device = device_, old = mesh]() mutable {
        device.destroyBuffer(old.vertexBuffer);
        device.destroyBuffer(old.indexBuffer);
    });
    mesh = Mesh{};
}
