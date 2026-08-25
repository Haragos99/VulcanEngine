#include "Plane.hpp"

Plane::Plane(RenderContext& ctx, float size) : SceneObject(ctx), halfSize_(size * 0.5f) {
    uploadMesh(buildGeometry(size));
    name = "Plane";
}

MeshData Plane::buildGeometry(float size) {
    MeshData m;
    const float h = size * 0.5f;
    const float t = size / 2.0f; // uv tiling factor
    const vmath::vec3 white(1.0f, 1.0f, 1.0f);
    m.vertices.push_back({{-h, 0.0f, -h}, white, {0.0f, 0.0f}});
    m.vertices.push_back({{ h, 0.0f, -h}, white, {t,    0.0f}});
    m.vertices.push_back({{ h, 0.0f,  h}, white, {t,    t}});
    m.vertices.push_back({{-h, 0.0f,  h}, white, {0.0f, t}});
    m.indices = {0, 1, 2, 2, 3, 0};
    return m;
}

void Plane::localBounds(vmath::vec3& mn, vmath::vec3& mx) const {
    mn = vmath::vec3(-halfSize_, -0.05f, -halfSize_);
    mx = vmath::vec3( halfSize_,  0.05f,  halfSize_);
}
