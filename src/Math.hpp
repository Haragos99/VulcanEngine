#pragma once
// -----------------------------------------------------------------------------
// Base math library for the Vulcan engine.
// Thin, Vulkan-aware wrapper around GLM so the rest of the engine has a single
// place to include math and get correct clip-space conventions.
// -----------------------------------------------------------------------------
#define GLM_FORCE_RADIANS            // all GLM angles are radians
#define GLM_FORCE_DEPTH_ZERO_TO_ONE  // Vulkan uses [0,1] depth (not [-1,1])
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace vmath {

using glm::vec2;
using glm::vec3;
using glm::vec4;
using glm::mat3;
using glm::mat4;

// Perspective projection with the Y axis flipped for Vulkan's clip space.
inline mat4 perspective(float fovYRadians, float aspect, float zNear, float zFar) {
    mat4 p = glm::perspective(fovYRadians, aspect, zNear, zFar);
    p[1][1] *= -1.0f; // GLM targets OpenGL; flip Y for Vulkan
    return p;
}

inline mat4 lookAt(const vec3& eye, const vec3& center, const vec3& up) {
    return glm::lookAt(eye, center, up);
}

inline mat4 translate(const vec3& t) { return glm::translate(mat4(1.0f), t); }
inline mat4 scale(const vec3& s)     { return glm::scale(mat4(1.0f), s); }
inline mat4 inverse(const mat4& m)   { return glm::inverse(m); }

inline float radians(float degrees)  { return glm::radians(degrees); }
inline vec3  normalize(const vec3& v) { return glm::normalize(v); }
inline vec3  cross(const vec3& a, const vec3& b) { return glm::cross(a, b); }

} // namespace vmath

// A world-space ray, used for mouse picking / object selection.
struct Ray {
    vmath::vec3 origin{0.0f};
    vmath::vec3 direction{0.0f, 0.0f, -1.0f};
};
