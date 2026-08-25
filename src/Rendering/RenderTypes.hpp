#pragma once
// -----------------------------------------------------------------------------
// Shared render data contracts (GPU-facing structs and enums). Kept free of any
// behaviour so every rendering class can depend on it without coupling.
// -----------------------------------------------------------------------------
#include "Math.hpp"

#include <cstdint>

// Number of frames the CPU may record ahead of the GPU.
inline constexpr int kMaxFramesInFlight = 2;

// Camera data shared by every object in a frame (descriptor set 0).
struct UniformBufferObject {
    alignas(16) vmath::mat4 view;
    alignas(16) vmath::mat4 proj;
};

// Per-object data pushed for each draw call.
struct PushConstants {
    alignas(16) vmath::mat4 model;
    alignas(16) vmath::vec4 color;
};

// The viewpoint for one frame. Keeps the renderer independent of the Camera
// class: the caller decides how view/projection are produced.
struct FrameView {
    vmath::mat4 view{1.0f};
    vmath::mat4 proj{1.0f};
    vmath::vec3 cameraPosition{0.0f};
};

// How the scene is rasterized.
enum class RenderMode {
    Solid,
    WireframeOnly,
    SolidWireframe,
    Raytrace
};

inline constexpr int kRenderModeCount = 4;

// Data for the fullscreen sphere raytracer.
struct RaytraceUBO {
    alignas(16) vmath::mat4 invViewProj;
    alignas(16) vmath::vec4 camPos;
    alignas(16) vmath::vec4 spheres[16]; // xyz = center, w = radius
    alignas(16) int32_t     count;
};
