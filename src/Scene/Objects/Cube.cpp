#include "Cube.hpp"

namespace {
void addQuad(MeshData& m, vmath::vec3 a, vmath::vec3 b, vmath::vec3 c, vmath::vec3 d) {
    uint32_t base = static_cast<uint32_t>(m.vertices.size());
    vmath::vec3 white(1.0f, 1.0f, 1.0f);
    m.vertices.push_back({a, white, {0.0f, 0.0f}});
    m.vertices.push_back({b, white, {1.0f, 0.0f}});
    m.vertices.push_back({c, white, {1.0f, 1.0f}});
    m.vertices.push_back({d, white, {0.0f, 1.0f}});
    m.indices.insert(m.indices.end(), {base, base + 1, base + 2, base + 2, base + 3, base});
}
} // namespace

Cube::Cube(RenderContext& ctx) : SceneObject(ctx) {
    uploadMesh(buildGeometry());
    name = "Cube";
}

MeshData Cube::buildGeometry() {
    MeshData m;
    vmath::vec3 p000(-0.5f, -0.5f, -0.5f), p100(0.5f, -0.5f, -0.5f);
    vmath::vec3 p110(0.5f, 0.5f, -0.5f),   p010(-0.5f, 0.5f, -0.5f);
    vmath::vec3 p001(-0.5f, -0.5f, 0.5f),  p101(0.5f, -0.5f, 0.5f);
    vmath::vec3 p111(0.5f, 0.5f, 0.5f),    p011(-0.5f, 0.5f, 0.5f);
    addQuad(m, p001, p101, p111, p011); // front  (+z)
    addQuad(m, p100, p000, p010, p110); // back   (-z)
    addQuad(m, p000, p001, p011, p010); // left   (-x)
    addQuad(m, p101, p100, p110, p111); // right  (+x)
    addQuad(m, p011, p111, p110, p010); // top    (+y)
    addQuad(m, p000, p100, p101, p001); // bottom (-y)
    return m;
}
