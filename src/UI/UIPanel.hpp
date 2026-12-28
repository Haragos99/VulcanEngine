#pragma once
// -----------------------------------------------------------------------------
// UIPanel: Dear ImGui control panel (GLFW + Vulkan backends). It attaches to the
// engine through IRenderBackend, so it knows nothing about the Renderer, the
// Scene layout or the Vulkan setup code.
// Owns nothing renderer-side except its own descriptor pool.
// -----------------------------------------------------------------------------
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include <vulkan/vulkan.h>

#include "FileDialog.hpp"
#include "GizmoMode.hpp"

struct GLFWwindow;
class IRenderBackend;
class SceneObject;
struct GpuTiming;

class UIPanel {
public:
    UIPanel() = default;
    ~UIPanel();

    using ImportModelCallback = std::function<void(const std::string&)>;

    void Init(GLFWwindow* window, const IRenderBackend& backend);
    void Shutdown();

    // Call once per frame BEFORE any ImGui::* calls.
    void BeginFrame();
    // Builds the control panel.
    void DrawTestPanel(const std::vector<std::unique_ptr<SceneObject>>& sceneObjects,
                       const std::vector<GpuTiming>& gpuTimings);
    // Call once per frame AFTER all ImGui::* calls, even if the frame ends up not
    // being drawn: ImGui requires every BeginFrame() to be closed.
    void EndFrame();
    // Records ImGui draw data into the given command buffer (inside the pass).
    void Render(VkCommandBuffer cmd);

    bool         RequestedRenderModeChange() { bool v = renderModeChangeRequested; renderModeChangeRequested = false; return v; }
    const float* GetClearColor() const { return clearColor; }
    void         SetImportModelCallback(ImportModelCallback cb) { importModelCallback = std::move(cb); }

    int  GetSelectedIndex() const { return selectedSceneObjectIndex; }
    bool HasSelection() const { return selectedSceneObjectIndex >= 0; }
    void SetSelectedIndex(int index) { selectedSceneObjectIndex = index; }

    GizmoMode GetGizmoMode() const { return gizmoMode; }

    // True when ImGui is using the mouse/keyboard (panel hovered/focused), so the
    // Engine should not also drive the camera.
    bool WantCaptureMouse() const;
    bool WantCaptureKeyboard() const;

private:
    // Imports the model once the user has picked one.
    void PollModelDialog();

    // Max simultaneous ImGui textures; the backend sizes its pool from this.
    static constexpr uint32_t kDescriptorPoolSize = 64;

    bool        initialized = false;
    GLFWwindow* window      = nullptr;

    float       clearColor[4]             = {0.0f, 0.2f, 0.4f, 1.0f};
    int         buttonClicks              = 0;
    bool        showDemoWindow            = false;
    bool        renderModeChangeRequested = false;
    int         selectedSceneObjectIndex  = -1;
    GizmoMode   gizmoMode                 = GizmoMode::Move;
    FileDialog  modelDialog;
    std::string selectedModelPath;
    ImportModelCallback importModelCallback;
};
