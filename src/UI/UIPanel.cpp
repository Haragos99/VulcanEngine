#include "UIPanel.hpp"
#include "GpuTimer.hpp"
#include "IRenderBackend.hpp"
#include "VulkanUtils.hpp"
#include "SceneObject.hpp"

#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_vulkan.h"

#include <optional>
#include <stdexcept>

UIPanel::~UIPanel() {
    Shutdown();
}

void UIPanel::Init(GLFWwindow* win, const IRenderBackend& backend) {
    if (initialized)
        return;

    window = win;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForVulkan(window, true);

    ImGui_ImplVulkan_InitInfo init{};
    init.ApiVersion                   = vkutil::kApiVersion;
    init.Instance                     = backend.instance();
    init.PhysicalDevice               = backend.physicalDevice();
    init.Device                       = backend.device();
    init.QueueFamily                  = backend.graphicsQueueFamily();
    init.Queue                        = backend.graphicsQueue();
    // The backend allocates separate SAMPLED_IMAGE and SAMPLER sets, so let it
    // size its own pool rather than guessing the types here.
    init.DescriptorPool               = VK_NULL_HANDLE;
    init.DescriptorPoolSize           = kDescriptorPoolSize;
    init.MinImageCount                = 2;
    init.ImageCount                   = backend.swapImageCount();
    // ImGui builds its own pipeline, so it needs the target formats as well. It
    // copies the format array, so `formats` only has to live until Init returns.
    const RenderTargetFormats formats = backend.targetFormats();
    init.UseDynamicRendering          = true;
    init.PipelineInfoMain.PipelineRenderingCreateInfo = formats.pipelineInfo();
    init.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
    if (!ImGui_ImplVulkan_Init(&init))
        throw std::runtime_error("Failed to initialize ImGui Vulkan backend");

    initialized = true;
}

void UIPanel::Shutdown() {
    if (!initialized)
        return;
    ImGui_ImplVulkan_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    initialized = false;
}

void UIPanel::BeginFrame() {
    if (!initialized)
        return;
    ImGui_ImplVulkan_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void UIPanel::DrawTestPanel(const std::vector<std::unique_ptr<SceneObject>>& sceneObjects,
                            const std::vector<GpuTiming>& gpuTimings) {
    if (!initialized)
        return;

    // Drop stale selection if the scene shrank.
    if (selectedSceneObjectIndex >= static_cast<int>(sceneObjects.size()))
        selectedSceneObjectIndex = -1;

    ImGui::Begin("Control Panel");

    ImGui::Text("Vulcan Engine - ImGui control panel");
    ImGui::Separator();

    ImGuiIO& io = ImGui::GetIO();
    ImGui::Text("Frame time: %.3f ms (%.1f FPS)", 1000.0f / io.Framerate, io.Framerate);

    if (ImGui::CollapsingHeader("GPU time", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (gpuTimings.empty()) ImGui::TextDisabled("No measurement yet");
        for (const GpuTiming& t : gpuTimings)
            ImGui::Text("%-14s %.3f ms", t.name.c_str(), t.milliseconds);
    }

    ImGui::Spacing();
    ImGui::Text("Button clicks: %d", buttonClicks);
    if (ImGui::Button("Click me"))
        ++buttonClicks;
    ImGui::SameLine();
    if (ImGui::Button("Reset"))
        buttonClicks = 0;

    ImGui::Spacing();
    if (ImGui::Button("Cycle render mode"))
        renderModeChangeRequested = true;

    ImGui::Spacing();
    ImGui::BeginDisabled(modelDialog.isOpen());
    if (ImGui::Button("Import OBJ model"))
        modelDialog.open();
    ImGui::EndDisabled();
    PollModelDialog();

    if (!selectedModelPath.empty()) {
        ImGui::SameLine();
        ImGui::TextDisabled("Loaded");
        ImGui::TextWrapped("Path: %s", selectedModelPath.c_str());
    } else {
        ImGui::SameLine();
        ImGui::TextDisabled("No file selected");
    }
    if (!modelDialog.error().empty())
        ImGui::TextWrapped("%s", modelDialog.error().c_str());

    ImGui::Spacing();
    ImGui::Text("Scene objects");
    // EndChild() must be called even when BeginChild() returns false.
    if (ImGui::BeginChild("SceneObjectList", ImVec2(0.0f, 140.0f), ImGuiChildFlags_Borders)) {
        if (sceneObjects.empty()) {
            ImGui::TextDisabled("No scene objects yet");
        } else {
            for (size_t i = 0; i < sceneObjects.size(); ++i) {
                const std::string label = sceneObjects[i]->name + " #" + std::to_string(i);
                const bool isSelected = (selectedSceneObjectIndex == static_cast<int>(i));
                if (ImGui::Selectable(label.c_str(), isSelected))
                    selectedSceneObjectIndex = static_cast<int>(i);
            }
        }
    }
    ImGui::EndChild();

    if (HasSelection() && selectedSceneObjectIndex < static_cast<int>(sceneObjects.size())) {
        ImGui::Text("Selected: %s", sceneObjects[selectedSceneObjectIndex]->name.c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton("Clear selection"))
            selectedSceneObjectIndex = -1;

        ImGui::Text("Gizmo mode");
        int mode = static_cast<int>(gizmoMode);
        ImGui::RadioButton("Move", &mode, static_cast<int>(GizmoMode::Move));
        ImGui::SameLine();
        ImGui::RadioButton("Scale", &mode, static_cast<int>(GizmoMode::Scale));
        gizmoMode = static_cast<GizmoMode>(mode);
    } else {
        ImGui::TextDisabled("No object selected");
    }

    ImGui::Spacing();
    ImGui::ColorEdit3("Clear color", clearColor);

    ImGui::Spacing();
    ImGui::Checkbox("Show ImGui demo window", &showDemoWindow);

    ImGui::End();

    if (showDemoWindow)
        ImGui::ShowDemoWindow(&showDemoWindow);
}

void UIPanel::PollModelDialog() {
    const std::optional<std::string> path = modelDialog.poll();
    if (!path)
        return;
    selectedModelPath = *path;
    if (importModelCallback)
        importModelCallback(selectedModelPath);
}

void UIPanel::EndFrame() {
    if (!initialized)
        return;
    ImGui::Render();
}

void UIPanel::Render(VkCommandBuffer cmd) {
    if (!initialized)
        return;
    ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), cmd);
}

bool UIPanel::WantCaptureMouse() const {
    return initialized && ImGui::GetIO().WantCaptureMouse;
}

bool UIPanel::WantCaptureKeyboard() const {
    return initialized && ImGui::GetIO().WantCaptureKeyboard;
}
