#include "DefaultSceneBuilder.hpp"

#include "ISceneObjectFactory.hpp"
#include "Scene.hpp"

DefaultSceneBuilder::DefaultSceneBuilder(const ISceneObjectFactory& factory) : factory_(factory) {}

void DefaultSceneBuilder::build(Scene& scene) const {
    auto place = [&scene](std::unique_ptr<SceneObject> obj, vmath::vec3 pos, vmath::vec4 col,
                          vmath::vec3 scl = vmath::vec3(1.0f)) {
        obj->position = pos;
        obj->color    = col;
        obj->scale    = scl;
        scene.add(std::move(obj));
    };

    place(factory_.createPlane(16.0f), {0.0f, 0.0f, 0.0f}, {0.55f, 0.55f, 0.60f, 1.0f});

    place(factory_.createCube(), {-3.0f, 0.5f, 0.0f}, {1.00f, 0.25f, 0.25f, 1.0f});
    place(factory_.createCube(), { 0.0f, 0.5f, 0.0f}, {0.25f, 1.00f, 0.35f, 1.0f});
    place(factory_.createCube(), { 3.0f, 0.5f, 0.0f}, {0.30f, 0.50f, 1.00f, 1.0f});

    place(factory_.createSphere(), {-1.5f, 0.5f, 2.5f}, {1.00f, 0.80f, 0.20f, 1.0f});
    place(factory_.createSphere(), { 1.5f, 0.5f, 2.5f}, {0.90f, 0.30f, 0.90f, 1.0f});
}
