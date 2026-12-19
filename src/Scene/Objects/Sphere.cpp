#include "Sphere.hpp"

#include <algorithm>
#include <cmath>

Sphere::Sphere(RenderContext& ctx, uint32_t segments, uint32_t rings) : SceneObject(ctx) {
    name = "Sphere";
    uploadMesh(buildGeometry(segments, rings));
}

MeshData Sphere::buildGeometry(uint32_t segments, uint32_t rings) {
    MeshData m;
    const float PI     = 3.14159265358979323846f;
    const float radius = 0.5f;
    const vmath::vec3 white(1.0f, 1.0f, 1.0f);

    for (uint32_t r = 0; r <= rings; ++r) {
        float v      = static_cast<float>(r) / static_cast<float>(rings);
        float phi    = v * PI;
        float sinPhi = std::sin(phi);
        float cosPhi = std::cos(phi);
        for (uint32_t s = 0; s <= segments; ++s) {
            float u     = static_cast<float>(s) / static_cast<float>(segments);
            float theta = u * PI * 2.0f;
            float x = sinPhi * std::cos(theta);
            float y = cosPhi;
            float z = sinPhi * std::sin(theta);
            m.vertices.push_back({{x * radius, y * radius, z * radius}, white, {u, v}});
        }
    }

    const uint32_t rowSize = segments + 1;
    for (uint32_t r = 0; r < rings; ++r) {
        for (uint32_t s = 0; s < segments; ++s) {
            uint32_t i0 = r * rowSize + s;
            uint32_t i1 = i0 + 1;
            uint32_t i2 = i0 + rowSize;
            uint32_t i3 = i2 + 1;
            m.indices.insert(m.indices.end(), {i0, i2, i1, i1, i2, i3});
        }
    }
    return m;
}

float Sphere::worldRadius() const {
    return 0.5f * std::max(scale.x, std::max(scale.y, scale.z));
}

bool Sphere::analyticSphere(vmath::vec4& out) const {
    out = vmath::vec4(position, worldRadius());
    return true;
}
