#pragma once
// -----------------------------------------------------------------------------
// WindowApp: owns the GLFW window and per-frame input state.
// Mirrors the DirectXEngine WindowApp + Mouse/Keyboard split, but built on GLFW.
// The Engine reads input from here each frame; Graphics borrows the window.
// -----------------------------------------------------------------------------
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <cstdint>

class WindowApp {
public:
    WindowApp(uint32_t width, uint32_t height, const char* title);
    ~WindowApp();

    WindowApp(const WindowApp&)            = delete;
    WindowApp& operator=(const WindowApp&) = delete;

    GLFWwindow* handle() const { return window; }
    bool        shouldClose() const;
    void        pollEvents();
    void        requestClose();

    uint32_t width()  const { return winWidth; }
    uint32_t height() const { return winHeight; }

    // ---- input queries (read by the Engine) ----
    bool   isKeyDown(int key)          const { return glfwGetKey(window, key) == GLFW_PRESS; }
    bool   isMouseButtonDown(int btn)  const { return mouseButtons[btn]; }
    double cursorX() const { return mouseX; }
    double cursorY() const { return mouseY; }

    // Mouse movement since the previous consume; resets the accumulator.
    void consumeMouseDelta(double& dx, double& dy);
    // Accumulated scroll since the previous consume; resets the accumulator.
    double consumeScroll();
    // Framebuffer resize flag (set by GLFW callback); resets on read.
    bool consumeResized();
    // Left-button double-click since the previous consume; writes the click
    // position and returns true once per double-click.
    bool consumeDoubleClick(double& x, double& y);

private:
    static void framebufferResizeCallback(GLFWwindow* w, int width, int height);
    static void mouseButtonCallback(GLFWwindow* w, int button, int action, int mods);
    static void cursorPosCallback(GLFWwindow* w, double x, double y);
    static void scrollCallback(GLFWwindow* w, double xoff, double yoff);

    GLFWwindow* window   = nullptr;
    uint32_t    winWidth  = 0;
    uint32_t    winHeight = 0;
    bool        resized   = false;

    bool   mouseButtons[8] = {false, false, false, false, false, false, false, false};
    double mouseX = 0.0, mouseY = 0.0;
    double lastMouseX = 0.0, lastMouseY = 0.0;
    bool   haveLastMouse = false;
    double scrollAccum = 0.0;

    // Double-click tracking.
    double lastClickTime = -1.0;
    double lastClickX = 0.0, lastClickY = 0.0;
    bool   doubleClickPending = false;
    double dcX = 0.0, dcY = 0.0;
};
