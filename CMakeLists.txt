cmake_minimum_required(VERSION 3.20)
project(VulcanEngine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- Dependencies ---
find_package(Vulkan REQUIRED)              # Vulkan SDK (headers + loader)
find_package(glfw3 CONFIG REQUIRED)        # windowing / input (vcpkg)
find_package(glm CONFIG REQUIRED)          # math (vcpkg)

# --- Dear ImGui (External submodule: External/imgui) ---
set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/External/imgui)
if(NOT EXISTS ${IMGUI_DIR}/imgui.cpp)
    message(FATAL_ERROR "Dear ImGui not found at ${IMGUI_DIR}. Run: git submodule update --init --recursive (or clone ocornut/imgui into External/imgui).")
endif()

set(IMGUI_SOURCES
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_vulkan.cpp
)

add_executable(VulcanEngine
    src/Core/main.cpp
    src/Core/Engine.cpp
    src/Core/WindowApp.cpp
    src/Core/CameraController.cpp

    src/Rendering/Core/DebugUtils.cpp
    src/Rendering/Core/VulkanDevice.cpp
    src/Rendering/Core/Swapchain.cpp

    src/Rendering/Resources/TextureDescriptorPool.cpp
    src/Rendering/Resources/CameraUniformBuffer.cpp
    src/Rendering/Resources/ScenePipelineLayout.cpp
    src/Rendering/Resources/FrameResources.cpp
    src/Rendering/Resources/ShaderLibrary.cpp
    src/Rendering/Resources/RenderContext.cpp
    src/Rendering/Resources/Texture.cpp
    src/Rendering/Resources/Shader.cpp

    src/Rendering/Passes/SkyboxRenderer.cpp
    src/Rendering/Passes/SceneObjectRenderer.cpp
    src/Rendering/Passes/RaytraceRenderer.cpp

    src/Rendering/Renderer.cpp

    src/Scene/Scene.cpp
    src/Scene/Objects/SceneObject.cpp
    src/Scene/Objects/Cube.cpp
    src/Scene/Objects/Sphere.cpp
    src/Scene/Objects/Plane.cpp
    src/Scene/Objects/MeshModel.cpp
    src/Scene/Loaders/ObjLoader.cpp
    src/Scene/Factory/SceneObjectFactory.cpp
    src/Scene/Factory/DefaultSceneBuilder.cpp
    src/Scene/Factory/ModelImporter.cpp

    src/UI/UIPanel.cpp

    ${IMGUI_SOURCES}
)

target_include_directories(VulcanEngine PRIVATE
    src
    src/Core
    src/Rendering
    src/Rendering/Core
    src/Rendering/Resources
    src/Rendering/Passes
    src/Scene
    src/Scene/Objects
    src/Scene/Loaders
    src/Scene/Factory
    src/UI
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
)
target_link_libraries(VulcanEngine PRIVATE
    Vulkan::Vulkan
    glfw
    glm::glm
)

# --- Shader compilation (GLSL -> SPIR-V) ---
find_program(GLSLC_EXECUTABLE
    NAMES glslc
    HINTS "$ENV{VULKAN_SDK}/Bin" "$ENV{VULKAN_SDK}/bin"
)
if(NOT GLSLC_EXECUTABLE)
    message(FATAL_ERROR "glslc not found. Install the Vulkan SDK and ensure VULKAN_SDK is set.")
endif()

set(SHADER_SOURCES
    ${CMAKE_SOURCE_DIR}/shaders/shader.vert
    ${CMAKE_SOURCE_DIR}/shaders/shader.frag
    ${CMAKE_SOURCE_DIR}/shaders/mesh.vert
    ${CMAKE_SOURCE_DIR}/shaders/mesh.frag
    ${CMAKE_SOURCE_DIR}/shaders/skybox.vert
    ${CMAKE_SOURCE_DIR}/shaders/skybox.frag
    ${CMAKE_SOURCE_DIR}/shaders/rt.vert
    ${CMAKE_SOURCE_DIR}/shaders/rt.frag
)

set(SHADER_OUTPUT_DIR ${CMAKE_BINARY_DIR}/shaders)
file(MAKE_DIRECTORY ${SHADER_OUTPUT_DIR})

set(SPV_FILES "")
foreach(shader ${SHADER_SOURCES})
    get_filename_component(fname ${shader} NAME)
    set(spv ${SHADER_OUTPUT_DIR}/${fname}.spv)
    add_custom_command(
        OUTPUT ${spv}
        COMMAND ${GLSLC_EXECUTABLE} ${shader} -o ${spv}
        DEPENDS ${shader}
        COMMENT "Compiling shader ${fname}"
        VERBATIM
    )
    list(APPEND SPV_FILES ${spv})
endforeach()

add_custom_target(Shaders DEPENDS ${SPV_FILES})
add_dependencies(VulcanEngine Shaders)

# Copy compiled shaders next to the executable so it can find them at runtime.
add_custom_command(TARGET VulcanEngine POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:VulcanEngine>/shaders
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${SHADER_OUTPUT_DIR} $<TARGET_FILE_DIR:VulcanEngine>/shaders
)
