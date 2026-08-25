#include "SceneObjectFactory.hpp"

#include "Cube.hpp"
#include "MeshModel.hpp"
#include "Plane.hpp"
#include "RenderContext.hpp"
#include "Sphere.hpp"

SceneObjectFactory::SceneObjectFactory(RenderContext& ctx) : ctx_(ctx) {}

std::unique_ptr<SceneObject> SceneObjectFactory::createCube() const {
    return std::make_unique<Cube>(ctx_);
}

std::unique_ptr<SceneObject> SceneObjectFactory::createSphere() const {
    return std::make_unique<Sphere>(ctx_);
}

std::unique_ptr<SceneObject> SceneObjectFactory::createPlane(float size) const {
    return std::make_unique<Plane>(ctx_, size);
}

std::unique_ptr<SceneObject> SceneObjectFactory::createModel(const MeshData& data,
                                                             const std::string& name) const {
    auto model = std::make_unique<MeshModel>(ctx_, data);
    if (!name.empty())
        model->name = name;
    return model;
}
