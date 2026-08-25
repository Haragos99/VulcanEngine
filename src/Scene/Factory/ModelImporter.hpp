#pragma once
// -----------------------------------------------------------------------------
// ModelImporter: turns a file path into a scene object. It composes a mesh
// loader (what format) with an object factory (what class), so neither the UI
// nor the renderer has to know about either.
// -----------------------------------------------------------------------------
#include <string>

class IMeshLoader;
class ISceneObjectFactory;
class Scene;

class ModelImporter {
public:
    ModelImporter(const ISceneObjectFactory& factory, const IMeshLoader& loader);

    // Loads `path` and appends the resulting model to `scene`.
    bool import(const std::string& path, Scene& scene) const;

private:
    static std::string nameFromPath(const std::string& path);

    const ISceneObjectFactory& factory_;
    const IMeshLoader&         loader_;
};
