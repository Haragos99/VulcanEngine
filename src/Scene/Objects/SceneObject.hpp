#pragma once
// -----------------------------------------------------------------------------
// SceneObject: abstract base for anything visible in the scene. It owns a GPU
// mesh, a texture and a shader, and knows how to transform, intersect and draw
// itself. Concrete shapes live in their own headers (Cube, Sphere, Plane,
// MeshModel) and are instantiated by SceneObjectFactory.
// -----------------------------------------------------------------------------
#include "Math.hpp"
#include "RenderContext.hpp"
#include "Vertex.hpp"

#include <memory>
#include <string>
#include <vulkan/vulkan.h>

class Texture;
class Shader;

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
    virtual void localBounds(vmath::vec3& mn, vmath::vec3& mx) const;

    // Optional analytic form for the raytracer (xyz = world center, w = radius).
    // Returning false means "I cannot be traced analytically".
    virtual bool analyticSphere(vmath::vec4& out) const;

    // Ray/AABB intersection in world space.
    bool intersect(const Ray& ray, float& outDistance) const;

    // Binds shader (solid/wireframe) + texture (set 1) + push + mesh, then draws.
    // The caller must have bound the camera descriptor set (0).
    void draw(VkCommandBuffer cmd, VkPipelineLayout layout, bool wireframe) const;

protected:
    // Uploads CPU geometry and takes ownership of the resulting GPU buffers.
    // Set `name` first: it labels the buffers.
    void uploadMesh(const MeshData& data);

    RenderContext* ctx_ = nullptr;
    Mesh           mesh_{};
};
