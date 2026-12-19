#pragma once
// -----------------------------------------------------------------------------
// Engine: composition root and frame loop. It wires the window, the renderer,
// the scene and the UI together and then does nothing but orchestrate them -
// every actual job lives in a dedicated class.
// -----------------------------------------------------------------------------
#include "Camera.hpp"
#include "CameraController.hpp"
#include "FrameTimer.hpp"
#include "WindowApp.hpp"

#include "ModelImporter.hpp"
#include "ObjLoader.hpp"
#include "RenderTypes.hpp"
#include "Renderer.hpp"
#include "Scene.hpp"
#include "SceneObjectFactory.hpp"
#include "UIPanel.hpp"

#include <memory>
#include <string>

class Engine {
public:
    Engine(uint32_t width = 1280, uint32_t height = 720);
    ~Engine();

    Engine(const Engine&)            = delete;
    Engine& operator=(const Engine&) = delete;

    int run();

private:
    void      buildUI();
    void      handleWindowInput(float deltaTime);
    void      handlePicking();
    FrameView makeFrameView() const;
    void      cycleRenderMode();
    void      importModel(const std::string& path);

    // Declaration order is destruction order in reverse: the scene (and the GPU
    // resources its objects own) must die before the renderer.
    std::unique_ptr<WindowApp>          window_;
    std::unique_ptr<Renderer>           renderer_;
    std::unique_ptr<SceneObjectFactory> factory_;
    std::unique_ptr<ModelImporter>      importer_;
    ObjLoader                           objLoader_;
    Scene                               scene_;
    UIPanel                             ui_;

    Camera           camera_;
    CameraController cameraController_;
    FrameTimer       timer_;
    RenderMode       renderMode_ = RenderMode::Solid;
    bool             rKeyLatch_  = false; // edge-detect 'R'
};
