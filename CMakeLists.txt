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

add_library(imgui STATIC
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_vulkan.cpp
)
target_include_directories(imgui PUBLIC ${IMGUI_DIR})
target_link_libraries(imgui PUBLIC Vulkan::Vulkan glfw)

# --- Vulkan Memory Allocator (header-only submodule) ---
set(VMA_DIR ${CMAKE_SOURCE_DIR}/External/VulkanMemoryAllocator)
if(NOT EXISTS ${VMA_DIR}/include/vk_mem_alloc.h)
    message(FATAL_ERROR "Vulkan Memory Allocator not found at ${VMA_DIR}. Run: git submodule update --init")
endif()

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

# --- Engine libraries ---
# Each library may only include headers of the libraries it links, and links only
# downwards:
#
#   Core <- ModelIO, Rendering <- Scene <- Passes <- UI <- VulcanEngine (App)
#
# PUBLIC: our headers include theirs, so whoever links us needs them too.
# PRIVATE: only our .cpp files use them.

# CMake accepts cycles between static libraries unless told otherwise.
set_property(GLOBAL PROPERTY GLOBAL_DEPENDS_NO_CYCLES ON)

# Keep the executable at the top of the build tree.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

add_subdirectory(src/Core)
add_subdirectory(src/ModelIO)
add_subdirectory(src/Rendering)
add_subdirectory(src/Scene)
add_subdirectory(src/Passes)
add_subdirectory(src/UI)
add_subdirectory(src/App)
