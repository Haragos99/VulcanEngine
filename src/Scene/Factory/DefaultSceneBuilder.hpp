#pragma once
// -----------------------------------------------------------------------------
// DefaultSceneBuilder: decides *what* the start-up scene contains. It uses the
// object factory to build things and the Scene to store them, so changing the
// default scene never touches the renderer or the scene classes.
// -----------------------------------------------------------------------------
class ISceneObjectFactory;
class Scene;

class DefaultSceneBuilder {
public:
    explicit DefaultSceneBuilder(const ISceneObjectFactory& factory);

    void build(Scene& scene) const;

private:
    const ISceneObjectFactory& factory_;
};
