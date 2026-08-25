#pragma once
// -----------------------------------------------------------------------------
// SceneObjectFactory: builds concrete scene objects on the GPU-backed
// RenderContext. This class - and only this class - knows which C++ type backs
// a "cube", a "sphere" or an imported model.
// -----------------------------------------------------------------------------
#include "ISceneObjectFactory.hpp"

class RenderContext;

class SceneObjectFactory : public ISceneObjectFactory {
public:
    explicit SceneObjectFactory(RenderContext& ctx);

    std::unique_ptr<SceneObject> createCube() const override;
    std::unique_ptr<SceneObject> createSphere() const override;
    std::unique_ptr<SceneObject> createPlane(float size) const override;
    std::unique_ptr<SceneObject> createModel(const MeshData& data,
                                             const std::string& name) const override;

private:
    RenderContext& ctx_;
};
