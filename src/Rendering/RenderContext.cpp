#include "RenderContext.hpp"
#include "VulkanUtils.hpp"
#include "Texture.hpp"
#include "Shader.hpp"

#include <cstring>
#include <memory>

using namespace vkutil;

RenderContext::RenderContext(VkDevice device, VkPhysicalDevice physical,
                             VkCommandPool pool, VkQueue queue,
                             VkDescriptorPool texturePool, VkDescriptorSetLayout textureSetLayout,
                             VkRenderPass renderPass, VkPipelineLayout pipelineLayout)
    : device_(device), physical_(physical), pool_(pool), queue_(queue) {
    // The context owns the shared default texture + shader that every object
    // adopts; each resource class handles its own GPU creation.
    defaultTexture = std::make_shared<Texture>(device, physical, pool, queue);
    defaultTexture->createCheckerboard();
    defaultTexture->allocateDescriptor(texturePool, textureSetLayout);

    defaultShader = std::make_shared<Shader>();
    defaultShader->load(device, renderPass, pipelineLayout, "shader.vert.spv", "shader.frag.spv");
}

uint32_t RenderContext::findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags props) const {
    VkPhysicalDeviceMemoryProperties mem{};
    vkGetPhysicalDeviceMemoryProperties(physical_, &mem);
    for (uint32_t i = 0; i < mem.memoryTypeCount; ++i)
        if ((typeFilter & (1 << i)) && (mem.memoryTypes[i].propertyFlags & props) == props)
            return i;
    throw std::runtime_error("RenderContext: no suitable memory type");
}

void RenderContext::createBuffer(VkDeviceSize size, VkBufferUsageFlags usage,
                                 VkMemoryPropertyFlags props, VkBuffer& buffer, VkDeviceMemory& mem) const {
    VkBufferCreateInfo bi{};
    bi.sType       = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bi.size        = size;
    bi.usage       = usage;
    bi.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    check(vkCreateBuffer(device_, &bi, nullptr, &buffer), "RenderContext buffer");

    VkMemoryRequirements req{};
    vkGetBufferMemoryRequirements(device_, buffer, &req);
    VkMemoryAllocateInfo ai{};
    ai.sType           = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    ai.allocationSize  = req.size;
    ai.memoryTypeIndex = findMemoryType(req.memoryTypeBits, props);
    check(vkAllocateMemory(device_, &ai, nullptr, &mem), "RenderContext buffer memory");
    vkBindBufferMemory(device_, buffer, mem, 0);
}

VkCommandBuffer RenderContext::beginSingleTime() const {
    VkCommandBufferAllocateInfo ai{};
    ai.sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    ai.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ai.commandPool        = pool_;
    ai.commandBufferCount = 1;
    VkCommandBuffer cmd;
    vkAllocateCommandBuffers(device_, &ai, &cmd);
    VkCommandBufferBeginInfo bi{};
    bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cmd, &bi);
    return cmd;
}

void RenderContext::endSingleTime(VkCommandBuffer cmd) const {
    vkEndCommandBuffer(cmd);
    VkSubmitInfo submit{};
    submit.sType              = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit.commandBufferCount = 1;
    submit.pCommandBuffers    = &cmd;
    vkQueueSubmit(queue_, 1, &submit, VK_NULL_HANDLE);
    vkQueueWaitIdle(queue_);
    vkFreeCommandBuffers(device_, pool_, 1, &cmd);
}

void RenderContext::uploadDeviceLocal(const void* data, VkDeviceSize size, VkBufferUsageFlags usage,
                                      VkBuffer& buffer, VkDeviceMemory& mem) const {
    VkBuffer staging = VK_NULL_HANDLE;
    VkDeviceMemory stagingMem = VK_NULL_HANDLE;
    createBuffer(size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                 VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                 staging, stagingMem);
    void* mapped;
    vkMapMemory(device_, stagingMem, 0, size, 0, &mapped);
    std::memcpy(mapped, data, static_cast<size_t>(size));
    vkUnmapMemory(device_, stagingMem);

    createBuffer(size, VK_BUFFER_USAGE_TRANSFER_DST_BIT | usage,
                 VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, buffer, mem);

    VkCommandBuffer cmd = beginSingleTime();
    VkBufferCopy region{};
    region.size = size;
    vkCmdCopyBuffer(cmd, staging, buffer, 1, &region);
    endSingleTime(cmd);

    vkDestroyBuffer(device_, staging, nullptr);
    vkFreeMemory(device_, stagingMem, nullptr);
}

Mesh RenderContext::createMesh(const MeshData& data) const {
    Mesh m;
    m.indexCount = static_cast<uint32_t>(data.indices.size());
    uploadDeviceLocal(data.vertices.data(), sizeof(Vertex) * data.vertices.size(),
                      VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, m.vertexBuffer, m.vertexMemory);
    uploadDeviceLocal(data.indices.data(), sizeof(uint32_t) * data.indices.size(),
                      VK_BUFFER_USAGE_INDEX_BUFFER_BIT, m.indexBuffer, m.indexMemory);
    return m;
}

void RenderContext::destroyMesh(Mesh& mesh) const {
    if (mesh.vertexBuffer) vkDestroyBuffer(device_, mesh.vertexBuffer, nullptr);
    if (mesh.vertexMemory) vkFreeMemory(device_, mesh.vertexMemory, nullptr);
    if (mesh.indexBuffer)  vkDestroyBuffer(device_, mesh.indexBuffer, nullptr);
    if (mesh.indexMemory)  vkFreeMemory(device_, mesh.indexMemory, nullptr);
    mesh = Mesh{};
}
