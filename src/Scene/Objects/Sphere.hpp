#pragma once
// -----------------------------------------------------------------------------
// Sphere: unit sphere primitive (radius 0.5). The raytrace render mode picks
// these out of the scene to build its analytic sphere list.
// -----------------------------------------------------------------------------
#include "SceneObject.hpp"

class Sphere : public SceneObject {
public:
    explicit Sphere(RenderContext& ctx, uint32_t segments = 32, uint32_t rings = 16);

    // Unit sphere of radius 0.5, centered at the origin.
    static MeshData buildGeometry(uint32_t segments, uint32_t rings);

    // Radius after scaling; used by the raytracer.
    float worldRadius() const;

    bool analyticSphere(vmath::vec4& out) const override;
};
