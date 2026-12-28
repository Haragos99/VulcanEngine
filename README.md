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

The engine builds and runs on **Windows** and **Linux** from the same sources.

| Dependency       | Purpose                                              | Windows                                 | Linux (Ubuntu package)           |
| ---------------- | ---------------------------------------------------- | --------------------------------------- | -------------------------------- |
| **C++17 compiler** | Builds the engine                                  | Visual Studio 2022 (MSVC)               | `g++`                            |
| **CMake** 3.20+  | Build system generator                               | `winget install Kitware.CMake`          | `cmake`, `make`                  |
| **Vulkan**       | Headers, loader, validation layers                   | `winget install KhronosGroup.VulkanSDK` | `libvulkan-dev`, `vulkan-validationlayers` |
| **glslc**        | Compiles `shaders/` to SPIR-V at build time          | part of the Vulkan SDK                  | `glslc`                          |
| **GLFW**         | Window + keyboard/mouse input                        | automatic, from `vcpkg.json`            | `libglfw3-dev`                   |
| **GLM**          | Vector/matrix math                                   | automatic, from `vcpkg.json`            | `libglm-dev`                     |
| **Dear ImGui**   | Control panel                                        | git submodule                           | git submodule                    |
| **VMA**          | GPU memory allocation                                | git submodule                           | git submodule                    |
| **vcpkg**        | Provides GLFW and GLM                                | expected at `C:\Tools\vcpkg`            | not used                         |
| **zenity**       | File dialog for "Import OBJ model"                   | not used                                | `zenity`                         |

You also need a graphics driver with Vulkan 1.3 support. Debug builds do not start without the
validation layers.

---

## Build and run

First fetch Dear ImGui and Vulkan Memory Allocator (pinned submodules in `External/`), on either platform:

```shell
git submodule update --init
```

### Windows

```powershell
cmake --preset windows-vcpkg
cmake --build --preset debug      # or: release
.\build\Debug\VulcanEngine.exe     # or: .\build\Release\VulcanEngine.exe
```

If vcpkg is not in `C:\Tools\vcpkg`, pass its location when configuring:

```powershell
cmake --preset windows-vcpkg -DCMAKE_TOOLCHAIN_FILE=<vcpkg folder>/scripts/buildsystems/vcpkg.cmake
```

### Linux

Tested on Ubuntu 24.10 with GCC 14. Install the dependencies once:

```bash
sudo apt install g++ cmake make libvulkan-dev vulkan-validationlayers glslc \
    libglfw3-dev libglm-dev zenity
```

Then build and run:

```bash
cmake --preset linux-debug            # or: linux-release
cmake --build --preset linux-debug --parallel
./out/linux-debug/VulcanEngine
```

### Runtime files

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
- **Dynamic rendering** — one color + one depth attachment (true 3D depth testing).
- **Pipeline** — single graphics pipeline, dynamic viewport/scissor, `PushConstants` carry each
  object's model matrix and color tint; a per-frame uniform buffer carries `view`/`proj`.
- **Texture** — an 8×8 procedural checkerboard uploaded via a staging buffer, sampled per-fragment.
- **Frames in flight** — double-buffered with per-image render-finished semaphores.
