#pragma once
// -----------------------------------------------------------------------------
// Plane: flat XZ ground quad. Overrides the bounds so picking uses a thin slab
// instead of the default unit cube.
// -----------------------------------------------------------------------------
#include "SceneObject.hpp"

class Plane : public SceneObject {
public:
    explicit Plane(RenderContext& ctx, float size = 16.0f);

    // XZ quad at y = 0, centered on the origin.
    static MeshData buildGeometry(float size);

    void localBounds(vmath::vec3& mn, vmath::vec3& mx) const override;

private:
    float halfSize_ = 8.0f;
};
