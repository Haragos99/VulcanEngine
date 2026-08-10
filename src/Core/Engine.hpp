#pragma once
// -----------------------------------------------------------------------------
// Engine: owns the window, the renderer and (later) the UI, and drives the main
// loop. Mirrors the DirectXEngine Engine class: it processes input, updates the
// scene and renders every frame.
// -----------------------------------------------------------------------------
#include "WindowApp.hpp"
#include "Graphics.hpp"
#include "UIPanel.hpp"

#include <memory>
#include <string>

class Engine {
public:
    Engine(uint32_t width = 1280, uint32_t height = 720);
    ~Engine();

    int run();

private:
    void processInput(float deltaTime);
    void renderUI();
    float calculateDeltaTime();
    void importModel(const std::string& path);

    std::unique_ptr<WindowApp> windowApp;
    std::unique_ptr<Graphics>  graphics;
    UIPanel                    ui;

    bool   rKeyLatch = false; // edge-detect 'R' to cycle render mode once per press
};
