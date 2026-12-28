#include "Engine.hpp"

#include "DefaultSceneBuilder.hpp"

#include <iostream>

Engine::Engine(uint32_t width, uint32_t height) {
    window_   = std::make_unique<WindowApp>(width, height, "Vulcan 3D Engine");
    renderer_ = std::make_unique<Renderer>(window_->handle());

    factory_  = std::make_unique<SceneObjectFactory>(renderer_->context());
    importer_ = std::make_unique<ModelImporter>(*factory_, objLoader_);

    DefaultSceneBuilder(*factory_).build(scene_);

    ui_.Init(window_->handle(), *renderer_);
    ui_.SetImportModelCallback([this](const std::string& path) { importModel(path); });

    // Draw the ImGui panel on top of the scene, inside the render pass.
    renderer_->setUiCallback([this](VkCommandBuffer cmd) { ui_.Render(cmd); });
}

Engine::~Engine() {
    if (renderer_) renderer_->waitIdle();
    ui_.Shutdown();
    scene_.clear();   // release GPU resources while the renderer is still alive
    importer_.reset();
    factory_.reset();
    renderer_.reset(); // destroy Vulkan (incl. the surface) before the window
    window_.reset();
}

int Engine::run() {
    while (!window_->shouldClose()) {
        window_->pollEvents();
        if (window_->consumeResized())
            renderer_->onResize();

        const float dt = timer_.tick();

        // Build the UI first so its draw data exists when the frame is recorded,
        // and so ImGui can report whether it wants the mouse/keyboard this frame.
        buildUI();

        handleWindowInput(dt);
        cameraController_.update(camera_, *window_, dt,
                                 ui_.WantCaptureMouse(), ui_.WantCaptureKeyboard());
        handlePicking();

        const float* c = ui_.GetClearColor();
        renderer_->setClearColor(c[0], c[1], c[2]);

        renderer_->drawFrame(makeFrameView(), scene_, renderMode_);
    }
    renderer_->waitIdle();
    return 0;
}

void Engine::buildUI() {
    ui_.BeginFrame();
    ui_.DrawTestPanel(scene_.objects(), renderer_->gpuTimings());
    ui_.EndFrame(); // not in the render callback: drawFrame() skips it on resize
    if (ui_.RequestedRenderModeChange())
        cycleRenderMode();
}

void Engine::handleWindowInput(float /*deltaTime*/) {
    if (window_->isKeyDown(GLFW_KEY_ESCAPE))
        window_->requestClose();

    // Cycle render mode once per 'R' press.
    const bool rDown = window_->isKeyDown(GLFW_KEY_R);
    if (rDown && !rKeyLatch_)
        cycleRenderMode();
    rKeyLatch_ = rDown;
}

void Engine::handlePicking() {
    // Double-click in the viewport selects the object under the cursor.
    double cx = 0.0, cy = 0.0;
    if (window_->consumeDoubleClick(cx, cy) && !ui_.WantCaptureMouse()) {
        const Ray ray = camera_.screenPointToRay(
            static_cast<float>(cx), static_cast<float>(cy),
            static_cast<float>(window_->width()), static_cast<float>(window_->height()));
        ui_.SetSelectedIndex(scene_.pick(ray));
    }
    scene_.setSelectedIndex(ui_.GetSelectedIndex());
}

FrameView Engine::makeFrameView() const {
    FrameView view{};
    view.view           = camera_.view();
    view.proj           = vmath::perspective(vmath::radians(camera_.fovDegrees),
                                             renderer_->aspectRatio(), 0.1f, 100.0f);
    view.cameraPosition = camera_.position();
    return view;
}

void Engine::cycleRenderMode() {
    renderMode_ = static_cast<RenderMode>(
        (static_cast<int>(renderMode_) + 1) % kRenderModeCount);
}

void Engine::importModel(const std::string& path) {
    std::cout << "[Import] requested model: " << path << std::endl;
    // Uploads use single-time command submissions, so drain in-flight work first.
    renderer_->waitIdle();
    importer_->import(path, scene_);
}
