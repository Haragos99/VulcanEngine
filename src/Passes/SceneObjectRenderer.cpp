#include "SceneObjectRenderer.hpp"

#include "DebugUtils.hpp"
#include "Scene.hpp"
#include "Shader.hpp"
#include "Texture.hpp"

namespace {
constexpr vmath::vec4 kSelectionColor{1.0f, 1.0f, 0.0f, 1.0f};
}

SceneObjectRenderer::SceneObjectRenderer(VkPipelineLayout pipelineLayout)
    : pipelineLayout_(pipelineLayout) {}

void SceneObjectRenderer::record(VkCommandBuffer cmd, const Scene& scene, RenderMode mode) const {
    switch (mode) {
        case RenderMode::Solid:          drawAll(cmd, scene, false); break;
        case RenderMode::WireframeOnly:  drawAll(cmd, scene, true);  break;
        case RenderMode::SolidWireframe: drawAll(cmd, scene, false);
                                         drawAll(cmd, scene, true);  break;
        case RenderMode::Raytrace:       return; // handled by RaytraceRenderer
    }
    drawSelectionHighlight(cmd, scene);
}

void SceneObjectRenderer::drawAll(VkCommandBuffer cmd, const Scene& scene, bool wireframe) const {
    for (const auto& obj : scene.objects())
        obj->draw(cmd, pipelineLayout_, wireframe);
}

void SceneObjectRenderer::drawSelectionHighlight(VkCommandBuffer cmd, const Scene& scene) const {
    const SceneObject* obj = scene.selectedObject();
    if (!obj || obj->mesh().indexCount == 0)
        return;

    const vkdebug::ScopedLabel label(cmd, "Selection highlight");
    if (obj->shader)  obj->shader->bind(cmd, true);
    if (obj->texture) obj->texture->bind(cmd, pipelineLayout_, 1);

    PushConstants pc{};
    pc.model = obj->modelMatrix();
    pc.color = kSelectionColor;
    vkCmdPushConstants(cmd, pipelineLayout_,
                       VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                       0, sizeof(pc), &pc);

    const Mesh& m = obj->mesh();
    VkDeviceSize offset = 0;
    vkCmdBindVertexBuffers(cmd, 0, 1, &m.vertexBuffer.handle, &offset);
    vkCmdBindIndexBuffer(cmd, m.indexBuffer.handle, 0, VK_INDEX_TYPE_UINT32);
    vkCmdDrawIndexed(cmd, m.indexCount, 1, 0, 0, 0);
}
