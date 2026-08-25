#include "Scene.hpp"

void Scene::add(std::unique_ptr<SceneObject> object) {
    if (object)
        objects_.push_back(std::move(object));
}

void Scene::clear() {
    objects_.clear();
    selectedIndex_ = -1;
}

int Scene::pick(const Ray& ray) const {
    int   best     = -1;
    float bestDist = 1e30f;
    for (size_t i = 0; i < objects_.size(); ++i) {
        float dist = 0.0f;
        if (objects_[i]->intersect(ray, dist) && dist < bestDist) {
            bestDist = dist;
            best     = static_cast<int>(i);
        }
    }
    return best;
}

void Scene::setSelectedIndex(int index) {
    selectedIndex_ = (index >= 0 && index < static_cast<int>(objects_.size())) ? index : -1;
}

const SceneObject* Scene::selectedObject() const {
    if (selectedIndex_ < 0 || selectedIndex_ >= static_cast<int>(objects_.size()))
        return nullptr;
    return objects_[selectedIndex_].get();
}
