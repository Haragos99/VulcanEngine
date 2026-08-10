#pragma once
// -----------------------------------------------------------------------------
// Orbit camera.
//  * Mouse drag  -> rotate around the scene (yaw / pitch)
//  * Mouse wheel -> zoom (change distance to target)
//  * Keyboard    -> move the camera target (WASD + Q/E)
// -----------------------------------------------------------------------------
#include "Math.hpp"
#include <cmath>

class Camera {
public:
    vmath::vec3 target{0.0f, 0.5f, 0.0f};
    float yaw        = -60.0f; // degrees, around Y axis
    float pitch      = 25.0f;  // degrees, up/down
    float distance   = 12.0f;  // distance from target
    float fovDegrees = 45.0f;

    // Mouse rotation (dx, dy in pixels).
    void rotate(float dx, float dy) {
        yaw   += dx * rotSpeed;
        pitch += dy * rotSpeed;
        if (pitch >  89.0f) pitch =  89.0f;
        if (pitch < -89.0f) pitch = -89.0f;
    }

    // Mouse-wheel zoom (positive = zoom in).
    void zoom(float amount) {
        distance -= amount * zoomSpeed;
        if (distance < 2.0f)  distance = 2.0f;
        if (distance > 60.0f) distance = 60.0f;
    }

    // Keyboard movement. dir components: x=right, y=up, z=forward (in view plane).
    void move(const vmath::vec3& dir, float dt) {
        vmath::vec3 f      = forward();
        vmath::vec3 flatF  = vmath::normalize(vmath::vec3(f.x, 0.0f, f.z));
        vmath::vec3 right  = vmath::normalize(vmath::cross(flatF, vmath::vec3(0, 1, 0)));
        vmath::vec3 up(0, 1, 0);
        target += (right * dir.x + up * dir.y + flatF * dir.z) * (moveSpeed * dt);
    }

    vmath::vec3 position() const {
        float ry = vmath::radians(yaw);
        float rp = vmath::radians(pitch);
        vmath::vec3 offset;
        offset.x = distance * std::cos(rp) * std::cos(ry);
        offset.y = distance * std::sin(rp);
        offset.z = distance * std::cos(rp) * std::sin(ry);
        return target + offset;
    }

    vmath::vec3 forward() const { return vmath::normalize(target - position()); }

    vmath::mat4 view() const {
        return vmath::lookAt(position(), target, vmath::vec3(0, 1, 0));
    }

    // Build a world-space picking ray from a pixel (origin at the top-left).
    Ray screenPointToRay(float sx, float sy, float sw, float sh) const {
        vmath::vec3 eye   = position();
        vmath::vec3 fwd   = vmath::normalize(target - eye);
        vmath::vec3 right = vmath::normalize(vmath::cross(fwd, vmath::vec3(0, 1, 0)));
        vmath::vec3 up    = vmath::cross(right, fwd);
        float fovY   = vmath::radians(fovDegrees);
        float aspect = sh == 0.0f ? 1.0f : sw / sh;
        float ty     = std::tan(fovY * 0.5f);
        float tx     = ty * aspect;
        float ndcx   = 2.0f * sx / sw - 1.0f;
        float ndcy   = 1.0f - 2.0f * sy / sh;
        vmath::vec3 dir = vmath::normalize(fwd + right * (ndcx * tx) + up * (ndcy * ty));
        return {eye, dir};
    }

private:
    float rotSpeed  = 0.25f;
    float zoomSpeed = 1.0f;
    float moveSpeed = 6.0f;
};
