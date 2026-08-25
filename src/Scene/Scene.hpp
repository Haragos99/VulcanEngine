#pragma once
// -----------------------------------------------------------------------------
// Scene: owns the scene objects and the current selection, and answers picking
// queries. It knows nothing about Vulkan, about how objects are built, or about
// how they are drawn.
// -----------------------------------------------------------------------------
#include "Math.hpp"
#include "SceneObject.hpp"

#include <memory>
#include <vector>

class Scene {
public:
    Scene() = default;
    ~Scene() = default;

    Scene(const Scene&)            = delete;
    Scene& operator=(const Scene&) = delete;

    void add(std::unique_ptr<SceneObject> object);
    void clear();

    const std::vector<std::unique_ptr<SceneObject>>& objects() const { return objects_; }
    std::vector<std::unique_ptr<SceneObject>>&       objects()       { return objects_; }
    size_t size() const { return objects_.size(); }

    // Index of the nearest object hit by the ray, or -1 for none.
    int pick(const Ray& ray) const;

    void setSelectedIndex(int index);
    int  selectedIndex() const { return selectedIndex_; }
    const SceneObject* selectedObject() const;

private:
    std::vector<std::unique_ptr<SceneObject>> objects_;
    int selectedIndex_ = -1;
};
