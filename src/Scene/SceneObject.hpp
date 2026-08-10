#pragma once
#include "Math.hpp"
#include "Vertex.hpp"        // Vertex, MeshData, Mesh, geometry::*
#include "RenderContext.hpp" // device/upload context used to build resources
#include <vulkan/vulkan.h>
#include <cstdint>
#include <string>
#include <memory>

class Texture;
class Shader;

// How an axis drag on the gizmo is interpreted (mirrors DirectXEngine GizmoMode).
enum class GizmoMode {
    Move,
    Scale
};

// ----------------------------------------------------------------------------
//  Abstract base for anything visible in the scene. Mirrors DirectXEngine
//  Object3D: the object owns its mesh, texture and shader and builds them in
//  its constructor via the RenderContext.
// ----------------------------------------------------------------------------
class SceneObject {
public:
    explicit SceneObject(RenderContext& ctx);
    virtual ~SceneObject();

    SceneObject(const SceneObject&)            = delete;
    SceneObject& operator=(const SceneObject&) = delete;

    vmath::vec3 position{0.0f, 0.0f, 0.0f};
    vmath::vec3 scale   {1.0f, 1.0f, 1.0f};
    vmath::vec4 color   {1.0f, 1.0f, 1.0f, 1.0f};
    std::string name    {"Object"};

    std::shared_ptr<Texture> texture;
    std::shared_ptr<Shader>  shader;

    // World transform used as the push-constant `model` matrix.
    vmath::mat4 modelMatrix() const;

    const Mesh& mesh() const { return mesh_; }

    // Local-space axis-aligned bounds (before position/scale). Default unit cube.
    virtual void localBounds(vmath::vec3& mn, vmath::vec3& mx) const {
        mn = vmath::vec3(-0.5f);
        mx = vmath::vec3( 0.5f);
    }

    // Ray/AABB intersection in world space.
    bool intersect(const Ray& ray, float& outDistance) const;

    // Binds shader (solid/wireframe) + texture (set 1) + push + mesh, then draws.
    // The caller must have bound the camera descriptor set (0).
    void draw(VkCommandBuffer cmd, VkPipelineLayout layout, bool wireframe) const;

protected:
    RenderContext* ctx_ = nullptr;
    Mesh           mesh_{};
};

// ----------------------------------------------------------------------------
//  Concrete primitives: each builds its own geometry in its constructor.
// ----------------------------------------------------------------------------
class Cube : public SceneObject {
public:
    explicit Cube(RenderContext& ctx) : SceneObject(ctx) {
        mesh_ = ctx.createMesh(geometry::createCube());
        name  = "Cube";
    }
};

class Sphere : public SceneObject {
public:
    explicit Sphere(RenderContext& ctx) : SceneObject(ctx) {
        mesh_ = ctx.createMesh(geometry::createSphere(32, 16));
        name  = "Sphere";
    }
};

class Plane : public SceneObject {
public:
    explicit Plane(RenderContext& ctx) : SceneObject(ctx) {
        mesh_ = ctx.createMesh(geometry::createPlane(16.0f));
        name  = "Plane";
    }
    void localBounds(vmath::vec3& mn, vmath::vec3& mx) const override {
        mn = vmath::vec3(-8.0f, -0.05f, -8.0f);
        mx = vmath::vec3( 8.0f,  0.05f,  8.0f);
    }
};

// Model loaded from an .obj at runtime; carries its own AABB for picking.
class MeshModel : public SceneObject {
public:
    MeshModel(RenderContext& ctx, const MeshData& data) : SceneObject(ctx) {
        mesh_ = ctx.createMesh(data);
        name  = "Model";
        bmin  = vmath::vec3( 1e30f);
        bmax  = vmath::vec3(-1e30f);
        for (const auto& v : data.vertices) {
            bmin.x = v.pos.x < bmin.x ? v.pos.x : bmin.x;
            bmin.y = v.pos.y < bmin.y ? v.pos.y : bmin.y;
            bmin.z = v.pos.z < bmin.z ? v.pos.z : bmin.z;
            bmax.x = v.pos.x > bmax.x ? v.pos.x : bmax.x;
            bmax.y = v.pos.y > bmax.y ? v.pos.y : bmax.y;
            bmax.z = v.pos.z > bmax.z ? v.pos.z : bmax.z;
        }
    }
    void localBounds(vmath::vec3& mn, vmath::vec3& mx) const override { mn = bmin; mx = bmax; }
    vmath::vec3 bmin{-0.5f};
    vmath::vec3 bmax{ 0.5f};
};
