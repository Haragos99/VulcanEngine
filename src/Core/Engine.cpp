#include "Engine.hpp"

#include <chrono>
#include <iostream>

Engine::Engine(uint32_t width, uint32_t height) {
    windowApp = std::make_unique<WindowApp>(width, height, "Vulcan 3D Engine");
    graphics  = std::make_unique<Graphics>(windowApp->handle(), width, height);

    ui.Init(windowApp->handle(), *graphics);
    ui.SetImportModelCallback([this](const std::string& path) { importModel(path); });

    // Draw the ImGui panel on top of the scene, inside the render pass.
    graphics->uiRenderCallback = [this](VkCommandBuffer cmd) { ui.Render(cmd); };
}

Engine::~Engine() {
    if (graphics) graphics->waitIdle();
    ui.Shutdown();
    graphics.reset();  // destroy Vulkan (incl. surface) before the window
    windowApp.reset();
}

int Engine::run() {
    while (!windowApp->shouldClose()) {
        windowApp->pollEvents();
        if (windowApp->consumeResized())
            graphics->onResize();

        const float dt = calculateDeltaTime();

        // Build the UI first so its draw data exists when the frame is recorded,
        // and so ImGui can report whether it wants the mouse/keyboard this frame.
        renderUI();

        processInput(dt);

        // Double-click in the viewport selects the object under the cursor.
        double cx = 0.0, cy = 0.0;
        if (windowApp->consumeDoubleClick(cx, cy) && !ui.WantCaptureMouse()) {
            const Ray ray = graphics->camera().screenPointToRay(
                static_cast<float>(cx), static_cast<float>(cy),
                static_cast<float>(windowApp->width()), static_cast<float>(windowApp->height()));
            ui.SetSelectedIndex(graphics->pickObject(ray));
        }
        graphics->setSelectedIndex(ui.GetSelectedIndex());

        const float* c = ui.GetClearColor();
        graphics->setClearColor(c[0], c[1], c[2]);

        graphics->update(dt);
        graphics->drawFrame();
    }
    graphics->waitIdle();
    return 0;
}

void Engine::renderUI() {
    ui.BeginFrame();
    ui.DrawTestPanel(graphics->sceneObjects());
    if (ui.RequestedRenderModeChange())
        graphics->cycleRenderMode();
}

void Engine::processInput(float deltaTime) {
    WindowApp& w   = *windowApp;
    Camera&    cam = graphics->camera();

    if (w.isKeyDown(GLFW_KEY_ESCAPE))
        w.requestClose();

    // Cycle render mode once per 'R' press.
    const bool rDown = w.isKeyDown(GLFW_KEY_R);
    if (rDown && !rKeyLatch)
        graphics->cycleRenderMode();
    rKeyLatch = rDown;

    // Always consume mouse deltas so orbiting never jumps after a pause.
    double dx = 0.0, dy = 0.0;
    w.consumeMouseDelta(dx, dy);
    const double scroll = w.consumeScroll();

    if (!ui.WantCaptureMouse()) {
        if (w.isMouseButtonDown(GLFW_MOUSE_BUTTON_LEFT))
            cam.rotate(static_cast<float>(dx), -static_cast<float>(dy));
        if (scroll != 0.0)
            cam.zoom(static_cast<float>(scroll));
    }

    if (!ui.WantCaptureKeyboard()) {
        vmath::vec3 dir(0.0f);
        if (w.isKeyDown(GLFW_KEY_W)) dir.z += 1.0f;
        if (w.isKeyDown(GLFW_KEY_S)) dir.z -= 1.0f;
        if (w.isKeyDown(GLFW_KEY_D)) dir.x += 1.0f;
        if (w.isKeyDown(GLFW_KEY_A)) dir.x -= 1.0f;
        if (w.isKeyDown(GLFW_KEY_E)) dir.y += 1.0f;
        if (w.isKeyDown(GLFW_KEY_Q)) dir.y -= 1.0f;
        if (dir.x != 0.0f || dir.y != 0.0f || dir.z != 0.0f)
            cam.move(dir, deltaTime);
    }
}

float Engine::calculateDeltaTime() {
    static auto previous = std::chrono::high_resolution_clock::now();
    auto now = std::chrono::high_resolution_clock::now();
    std::chrono::duration<float> elapsed = now - previous;
    previous = now;
    return elapsed.count();
}

void Engine::importModel(const std::string& path) {
    std::cout << "[Import] requested model: " << path << std::endl;
    graphics->importModel(path);
}
