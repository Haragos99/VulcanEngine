#pragma once
// -----------------------------------------------------------------------------
// Cube: unit cube primitive. It owns the description of its own geometry;
// instantiation and placement are the SceneObjectFactory's job.
// -----------------------------------------------------------------------------
#include "SceneObject.hpp"

class Cube : public SceneObject {
public:
    explicit Cube(RenderContext& ctx);

    // Unit cube centered at the origin (-0.5 .. 0.5). Also used for the skybox.
    static MeshData buildGeometry();
};
