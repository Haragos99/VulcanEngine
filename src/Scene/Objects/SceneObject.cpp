#include "SceneObject.hpp"
#include "DebugUtils.hpp"
#include "RenderTypes.hpp" // PushConstants
#include "Shader.hpp"
#include "Texture.hpp"

#include <algorithm>
#include <cmath>

SceneObject::SceneObject(RenderContext& ctx) : ctx_(&ctx) {
    // Adopt the shared defaults; a subclass may replace them (e.g. MeshModel).
    texture = ctx.defaultTexture;
    shader  = ctx.defaultShader;
}

SceneObject::~SceneObject() {
    if (ctx_)
        ctx_->destroyMesh(mesh_);
}

void SceneObject::uploadMesh(const MeshData& data) {
    if (!ctx_) return;
    ctx_->destroyMesh(mesh_); // replacing a mesh must not leak the old one
    mesh_ = ctx_->createMesh(data, name);
}

vmath::mat4 SceneObject::modelMatrix() const {
    return vmath::translate(position) * vmath::scale(scale);
}

void SceneObject::localBounds(vmath::vec3& mn, vmath::vec3& mx) const {
    mn = vmath::vec3(-0.5f);
    mx = vmath::vec3( 0.5f);
}

bool SceneObject::analyticSphere(vmath::vec4&) const {
    return false;
}

void SceneObject::draw(VkCommandBuffer cmd, VkPipelineLayout layout, bool wireframe) const {
    if (mesh_.indexCount == 0)
        return;
    const vkdebug::ScopedLabel label(cmd, name.c_str());
    if (shader)
        shader->bind(cmd, wireframe);
    if (texture)
        texture->bind(cmd, layout, 1); // set 1 = combined image sampler

    PushConstants pc{};
    pc.model = modelMatrix();
    pc.color = color;
    vkCmdPushConstants(cmd, layout,
                       VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                       0, sizeof(pc), &pc);

    VkDeviceSize offset = 0;
    vkCmdBindVertexBuffers(cmd, 0, 1, &mesh_.vertexBuffer.handle, &offset);
    vkCmdBindIndexBuffer(cmd, mesh_.indexBuffer.handle, 0, VK_INDEX_TYPE_UINT32);
    vkCmdDrawIndexed(cmd, mesh_.indexCount, 1, 0, 0, 0);
}

bool SceneObject::intersect(const Ray& ray, float& outDistance) const {
    // World-space AABB: local bounds scaled and translated (objects are unrotated).
    vmath::vec3 lmn, lmx;
    localBounds(lmn, lmx);
    vmath::vec3 mn = position + lmn * scale;
    vmath::vec3 mx = position + lmx * scale;

    // Slab test.
    float tmin = 0.0f;
    float tmax = 1e30f;
    for (int i = 0; i < 3; ++i) {
        float o = ray.origin[i];
        float d = ray.direction[i];
        if (std::abs(d) < 1e-8f) {
            if (o < mn[i] || o > mx[i]) return false; // parallel & outside slab
        } else {
            float inv = 1.0f / d;
            float t1 = (mn[i] - o) * inv;
            float t2 = (mx[i] - o) * inv;
            if (t1 > t2) std::swap(t1, t2);
            tmin = t1 > tmin ? t1 : tmin;
            tmax = t2 < tmax ? t2 : tmax;
            if (tmin > tmax) return false;
        }
    }
    outDistance = tmin;
    return true;
}
