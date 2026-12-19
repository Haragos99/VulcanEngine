# Vulcan — a small 3D engine on the Vulkan API

Vulcan is a minimal real-time 3D application framework written in **C++17** on top of the
**Vulkan** graphics API. It renders a lit scene of **3 colored cubes on a plane**, with an
interactive orbit **camera** controlled by keyboard and mouse, and a simple procedural
**color texture**.

This project implements every item from `requrments.txt`:

| Requirement                              | Where it lives                                   |
| ---------------------------------------- | ------------------------------------------------ |
| Simple color textures                    | `Texture::createCheckerboard`                    |
| Base math library                        | `src/Core/Math.hpp` (Vulkan-aware GLM wrapper)   |
| Camera moved with the keyboard           | `Camera::move` + `CameraController`              |
| Mouse rotation of the scene              | `Camera::rotate` + cursor callback               |
| Mouse zoom                               | `Camera::zoom` + scroll callback                 |
| Scene with simple objects (cube)         | `src/Scene/Objects/`                             |
| 3 cubes on a plane with sample colors    | `DefaultSceneBuilder`                            |

---

## Project structure

The layout follows the DirectX 11 project
[DirectXEngine](https://github.com/Haragos99/DirectXEngine), which is the reference for the
features being ported. Each folder in `src/` is a static library that depends only downwards:

```text
Core <- ModelIO, Rendering <- Scene <- Passes <- UI <- App
```

`Passes` (render passes and `Renderer`) is the one layer specific to this Vulkan version.

---

## Dependencies

Everything below is what the project needs to build and run, and why.

| Dependency          | Version (installed) | Purpose                                              | How it was installed          |
| ------------------- | ------------------- | ---------------------------------------------------- | ----------------------------- |
| **Vulkan SDK**      | 1.4.350.0           | Vulkan headers, loader, validation layers, `glslc`   | `winget install KhronosGroup.VulkanSDK` |
| **CMake**           | 4.4.1               | Build system generator                               | `winget install Kitware.CMake` |
| **GLFW**            | 3.4                 | Cross-platform window + keyboard/mouse input         | automatic, from `vcpkg.json` |
| **GLM**             | 1.0.2               | Vector/matrix math                                   | automatic, from `vcpkg.json` |
| **MSVC / VS 2022**  | (existing)          | C++17 compiler                                        | Visual Studio (already present) |
| **vcpkg**           | (existing)          | C++ package manager for GLFW/GLM                     | already at `C:\Tools\vcpkg`   |

> `glslc` (from the Vulkan SDK) compiles the GLSL shaders in `shaders/` to SPIR-V at build time.

---

## Build

From the project root:

```powershell
# Fetch Dear ImGui (pinned submodule in External/imgui)
git submodule update --init

# Configure (uses the vcpkg toolchain; CMake auto-selects the installed VS generator)
cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE=C:/Tools/vcpkg/scripts/buildsystems/vcpkg.cmake

# Build (Debug)
cmake --build build --config Debug
```

Or, using the provided preset:

```powershell
cmake --preset windows-vcpkg
cmake --build --preset debug
```

## Run

```powershell
.\build\Debug\VulcanEngine.exe
```

The executable looks for compiled shaders in a `shaders/` folder next to it; the build copies
them there automatically.
Textures and models are read from `resources/`, found by searching upward from
the executable, so the program can be started from any folder.

---

## Controls

| Input                 | Action                          |
| --------------------- | ------------------------------- |
| **Left mouse drag**   | Rotate (orbit) around the scene |
| **Mouse wheel**       | Zoom in / out                   |
| **W / S**             | Move camera forward / back      |
| **A / D**             | Move camera left / right        |
| **Q / E**             | Move camera down / up           |
| **Esc**               | Quit                            |

---

## Result

![Vulcan Demo](resources/result.png)

## Architecture at a glance

- **Instance / device / swapchain** — standard Vulkan bring-up with validation layers in Debug.
- **Render pass** — one color + one depth attachment (true 3D depth testing).
- **Pipeline** — single graphics pipeline, dynamic viewport/scissor, `PushConstants` carry each
  object's model matrix and color tint; a per-frame uniform buffer carries `view`/`proj`.
- **Texture** — an 8×8 procedural checkerboard uploaded via a staging buffer, sampled per-fragment.
- **Frames in flight** — double-buffered with per-image render-finished semaphores.
