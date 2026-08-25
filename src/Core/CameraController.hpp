#pragma once
// -----------------------------------------------------------------------------
// CameraController: translates raw window input into camera movement. Keeping
// it apart from the Engine means input mapping can change without touching the
// frame loop, and the Camera stays a pure view model.
// -----------------------------------------------------------------------------
class Camera;
class WindowApp;

class CameraController {
public:
    // `blockMouse` / `blockKeyboard` are set when the UI is using that device.
    void update(Camera& camera, WindowApp& window, float deltaTime,
                bool blockMouse, bool blockKeyboard) const;
};
