#include "ModelImporter.hpp"

#include "IMeshLoader.hpp"
#include "ISceneObjectFactory.hpp"
#include "Scene.hpp"

#include <iostream>

ModelImporter::ModelImporter(const ISceneObjectFactory& factory, const IMeshLoader& loader)
    : factory_(factory), loader_(loader) {}

std::string ModelImporter::nameFromPath(const std::string& path) {
    size_t slash = path.find_last_of("/\\");
    std::string file = slash == std::string::npos ? path : path.substr(slash + 1);
    size_t dot = file.find_last_of('.');
    return "Model:" + (dot == std::string::npos ? file : file.substr(0, dot));
}

bool ModelImporter::import(const std::string& path, Scene& scene) const {
    MeshData data = loader_.load(path);
    if (data.vertices.empty() || data.indices.empty()) {
        std::cerr << "[Import] No geometry loaded from: " << path << std::endl;
        return false;
    }

    scene.add(factory_.createModel(data, nameFromPath(path)));
    std::cout << "[Import] Loaded " << data.vertices.size() << " vertices from " << path << std::endl;
    return true;
}
