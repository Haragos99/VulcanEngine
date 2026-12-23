#include "RenderContext.hpp"
#include "Shader.hpp"
#include "Sync.hpp"
#include "Texture.hpp"
#include "TextureDescriptorPool.hpp"
#include "VulkanDevice.hpp"

#include <cstring>

RenderContext::RenderContext(const VulkanDevice& device, const TextureDescriptorPool& texturePool,
                             const RenderTargetFormats& formats,
                             VkPipelineLayout pipelineLayout)
    : device_(device),
      texturePool_(texturePool),
      shaders_(device.handle(), formats, pipelineLayout) {
    defaultTexture = std::make_shared<Texture>(device_.handle(), device_.physicalDevice(),
                                               device_.commandPool(), device_.graphicsQueue(),
                                               "Checkerboard texture");
    defaultTexture->createCheckerboard();
    defaultTexture->allocateDescriptor(texturePool_.pool(), texturePool_.layout());

    defaultShader = shaders_.get("shader.vert.spv", "shader.frag.spv");
}

RenderContext::~RenderContext() = default;

void RenderContext::waitIdle() const {
    device_.waitIdle();
}

std::shared_ptr<Texture> RenderContext::createSolidColorTexture(float r, float g, float b,
                                                                float a) const {
    auto texture = std::make_shared<Texture>(device_.handle(), device_.physicalDevice(),
                                             device_.commandPool(), device_.graphicsQueue(),
                                             "Solid color texture");
    texture->createSolidColor(r, g, b, a);
    texture->allocateDescriptor(texturePool_.pool(), texturePool_.layout());
    return texture;
}

VkCommandBuffer RenderContext::beginSingleTime() const {
    VkCommandBufferAllocateInfo ai{};
    ai.sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    ai.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ai.commandPool        = device_.commandPool();
    ai.commandBufferCount = 1;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    vkAllocateCommandBuffers(device_.handle(), &ai, &cmd);
    VkCommandBufferBeginInfo bi{};
    bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cmd, &bi);
    return cmd;
}

void RenderContext::endSingleTime(VkCommandBuffer cmd) const {
    vkEndCommandBuffer(cmd);
    vksync::submit(device_.graphicsQueue(), cmd);
    vkQueueWaitIdle(device_.graphicsQueue());
    vkFreeCommandBuffers(device_.handle(), device_.commandPool(), 1, &cmd);
}

void RenderContext::uploadDeviceLocal(const void* data, VkDeviceSize size, VkBufferUsageFlags usage,
                                      VkBuffer& buffer, VkDeviceMemory& mem,
                                      const std::string& name) const {
    VkBuffer       staging    = VK_NULL_HANDLE;
    VkDeviceMemory stagingMem = VK_NULL_HANDLE;
    device_.createBuffer(size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                         VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                         staging, stagingMem, name + " staging");
    void* mapped = nullptr;
    vkMapMemory(device_.handle(), stagingMem, 0, size, 0, &mapped);
    std::memcpy(mapped, data, static_cast<size_t>(size));
    vkUnmapMemory(device_.handle(), stagingMem);

    device_.createBuffer(size, VK_BUFFER_USAGE_TRANSFER_DST_BIT | usage,
                         VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, buffer, mem, name);

    VkCommandBuffer cmd = beginSingleTime();
    VkBufferCopy region{};
    region.size = size;
    vkCmdCopyBuffer(cmd, staging, buffer, 1, &region);
    // Make the copied data visible to the draws that read it as vertices or indices.
    vksync::recordMemoryBarrier(cmd,
        VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
        VK_PIPELINE_STAGE_2_VERTEX_INPUT_BIT,
        VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT | VK_ACCESS_2_INDEX_READ_BIT);
    endSingleTime(cmd);

    vkDestroyBuffer(device_.handle(), staging, nullptr);
    vkFreeMemory(device_.handle(), stagingMem, nullptr);
}

Mesh RenderContext::createMesh(const MeshData& data, const std::string& name) const {
    Mesh m;
    m.indexCount = static_cast<uint32_t>(data.indices.size());
    uploadDeviceLocal(data.vertices.data(), sizeof(Vertex) * data.vertices.size(),
                      VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, m.vertexBuffer, m.vertexMemory,
                      name + " vertices");
    uploadDeviceLocal(data.indices.data(), sizeof(uint32_t) * data.indices.size(),
                      VK_BUFFER_USAGE_INDEX_BUFFER_BIT, m.indexBuffer, m.indexMemory,
                      name + " indices");
    return m;
}

void RenderContext::destroyMesh(Mesh& mesh) const {
    VkDevice dev = device_.handle();
    if (mesh.vertexBuffer) vkDestroyBuffer(dev, mesh.vertexBuffer, nullptr);
    if (mesh.vertexMemory) vkFreeMemory(dev, mesh.vertexMemory, nullptr);
    if (mesh.indexBuffer)  vkDestroyBuffer(dev, mesh.indexBuffer, nullptr);
    if (mesh.indexMemory)  vkFreeMemory(dev, mesh.indexMemory, nullptr);
    mesh = Mesh{};
}
