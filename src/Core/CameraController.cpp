#include "CameraController.hpp"

#include "Camera.hpp"
#include "WindowApp.hpp"

void CameraController::update(Camera& camera, WindowApp& window, float deltaTime,
                              bool blockMouse, bool blockKeyboard) const {
    // Always consume mouse deltas so orbiting never jumps after a pause.
    double dx = 0.0, dy = 0.0;
    window.consumeMouseDelta(dx, dy);
    const double scroll = window.consumeScroll();

    if (!blockMouse) {
        if (window.isMouseButtonDown(GLFW_MOUSE_BUTTON_LEFT))
            camera.rotate(static_cast<float>(dx), -static_cast<float>(dy));
        if (scroll != 0.0)
            camera.zoom(static_cast<float>(scroll));
    }

    if (!blockKeyboard) {
        vmath::vec3 dir(0.0f);
        if (window.isKeyDown(GLFW_KEY_W)) dir.z += 1.0f;
        if (window.isKeyDown(GLFW_KEY_S)) dir.z -= 1.0f;
        if (window.isKeyDown(GLFW_KEY_D)) dir.x += 1.0f;
        if (window.isKeyDown(GLFW_KEY_A)) dir.x -= 1.0f;
        if (window.isKeyDown(GLFW_KEY_E)) dir.y += 1.0f;
        if (window.isKeyDown(GLFW_KEY_Q)) dir.y -= 1.0f;
        if (dir.x != 0.0f || dir.y != 0.0f || dir.z != 0.0f)
            camera.move(dir, deltaTime);
    }
}
