#pragma once
// -----------------------------------------------------------------------------
// ISceneObjectFactory: the single abstraction responsible for *creating* scene
// objects. Nothing else in the engine calls `new Cube` - the renderer, the
// scene builder and the model importer all go through this interface, so a test
// or a tool can swap in a different factory (Dependency Inversion).
// -----------------------------------------------------------------------------
#include "Math.hpp"
#include "Vertex.hpp"

#include <memory>
#include <string>

class SceneObject;

class ISceneObjectFactory {
public:
    virtual ~ISceneObjectFactory() = default;

    virtual std::unique_ptr<SceneObject> createCube() const = 0;
    virtual std::unique_ptr<SceneObject> createSphere() const = 0;
    virtual std::unique_ptr<SceneObject> createPlane(float size) const = 0;
    virtual std::unique_ptr<SceneObject> createModel(const MeshData& data,
                                                     const std::string& name) const = 0;
};
