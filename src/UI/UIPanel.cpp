#include "UIPanel.hpp"
#include "Graphics.hpp"

#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_vulkan.h"

#include <stdexcept>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#endif

UIPanel::~UIPanel() {
    Shutdown();
}

void UIPanel::Init(GLFWwindow* win, Graphics& graphics) {
    if (initialized)
        return;

    window = win;
    device = graphics.logicalDevice();

    // ImGui needs its own descriptor pool (combined image samplers for textures).
    VkDescriptorPoolSize poolSize{};
    poolSize.type            = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    poolSize.descriptorCount = 64;

    VkDescriptorPoolCreateInfo poolInfo{};
    poolInfo.sType         = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.flags         = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    poolInfo.maxSets       = 64;
    poolInfo.poolSizeCount = 1;
    poolInfo.pPoolSizes    = &poolSize;
    if (vkCreateDescriptorPool(device, &poolInfo, nullptr, &descriptorPool) != VK_SUCCESS)
        throw std::runtime_error("Failed to create ImGui descriptor pool");

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForVulkan(window, true);

    ImGui_ImplVulkan_InitInfo init{};
    init.ApiVersion               = VK_API_VERSION_1_2;
    init.Instance                 = graphics.instance();
    init.PhysicalDevice           = graphics.physicalGpu();
    init.Device                   = device;
    init.QueueFamily              = graphics.graphicsFamilyIndex();
    init.Queue                    = graphics.graphicsQueueHandle();
    init.DescriptorPool           = descriptorPool;
    init.MinImageCount            = 2;
    init.ImageCount               = graphics.swapImageCount();
    init.PipelineInfoMain.RenderPass   = graphics.renderPassHandle();
    init.PipelineInfoMain.Subpass      = 0;
    init.PipelineInfoMain.MSAASamples  = VK_SAMPLE_COUNT_1_BIT;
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
    if (descriptorPool != VK_NULL_HANDLE) {
        vkDestroyDescriptorPool(device, descriptorPool, nullptr);
        descriptorPool = VK_NULL_HANDLE;
    }
    initialized = false;
}

void UIPanel::BeginFrame() {
    if (!initialized)
        return;
    ImGui_ImplVulkan_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void UIPanel::DrawTestPanel(const std::vector<std::unique_ptr<SceneObject>>& sceneObjects) {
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
    if (ImGui::Button("Import OBJ model"))
        OpenModelDialog();

    if (!selectedModelPath.empty()) {
        ImGui::SameLine();
        ImGui::TextDisabled("Loaded");
        ImGui::TextWrapped("Path: %s", selectedModelPath.c_str());
    } else {
        ImGui::SameLine();
        ImGui::TextDisabled("No file selected");
    }

    ImGui::Spacing();
    ImGui::Text("Scene objects");
    if (ImGui::BeginChild("SceneObjectList", ImVec2(0.0f, 140.0f), true)) {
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
        ImGui::EndChild();
    }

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

void UIPanel::OpenModelDialog() {
#ifdef _WIN32
    OPENFILENAMEA ofn = {};
    char fileBuffer[MAX_PATH] = "";
    ofn.lStructSize  = sizeof(ofn);
    ofn.hwndOwner    = nullptr;
    ofn.lpstrFile    = fileBuffer;
    ofn.nMaxFile     = MAX_PATH;
    ofn.lpstrFilter  = "Wavefront OBJ (*.obj)\0*.obj\0All Files\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.Flags        = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameA(&ofn)) {
        selectedModelPath = fileBuffer;
        if (importModelCallback)
            importModelCallback(selectedModelPath);
    }
#endif
}

void UIPanel::Render(VkCommandBuffer cmd) {
    if (!initialized)
        return;
    ImGui::Render();
    ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), cmd);
}

bool UIPanel::WantCaptureMouse() const {
    return initialized && ImGui::GetIO().WantCaptureMouse;
}

bool UIPanel::WantCaptureKeyboard() const {
    return initialized && ImGui::GetIO().WantCaptureKeyboard;
}
