#pragma once
// -----------------------------------------------------------------------------
// UIPanel: Dear ImGui control panel (GLFW + Vulkan backends).
// Mirrors the DirectXEngine UIPanel: FPS, buttons, render-mode cycling, OBJ
// import, scene object list + selection, gizmo Move/Scale mode, clear color.
// Owns nothing renderer-side except its own descriptor pool; borrows the
// device/queue/render pass from Graphics.
// -----------------------------------------------------------------------------
#include <vulkan/vulkan.h>
#include <vector>
#include <memory>
#include <string>
#include <functional>

#include "SceneObject.hpp" // SceneObject, GizmoMode

struct GLFWwindow;
class Graphics;

class UIPanel {
public:
    UIPanel() = default;
    ~UIPanel();

    using ImportModelCallback = std::function<void(const std::string&)>;

    void Init(GLFWwindow* window, Graphics& graphics);
    void Shutdown();

    // Call once per frame BEFORE any ImGui::* calls.
    void BeginFrame();
    // Builds the control panel.
    void DrawTestPanel(const std::vector<std::unique_ptr<SceneObject>>& sceneObjects);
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
    void OpenModelDialog();

    bool             initialized    = false;
    GLFWwindow*      window         = nullptr;
    VkDevice         device         = VK_NULL_HANDLE;
    VkDescriptorPool descriptorPool = VK_NULL_HANDLE;

    float       clearColor[4]           = {0.0f, 0.2f, 0.4f, 1.0f};
    int         buttonClicks            = 0;
    bool        showDemoWindow          = false;
    bool        renderModeChangeRequested = false;
    int         selectedSceneObjectIndex  = -1;
    GizmoMode   gizmoMode               = GizmoMode::Move;
    std::string selectedModelPath;
    ImportModelCallback importModelCallback;
};
