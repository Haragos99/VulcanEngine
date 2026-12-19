#include "WindowApp.hpp"

#include <cmath>
#include <stdexcept>
#include <string>

namespace {
std::runtime_error glfwFailure(const std::string& what) {
    const char* reason = nullptr;
    glfwGetError(&reason);
    return std::runtime_error(what + ": " + (reason ? reason : "unknown GLFW error"));
}
} // namespace

WindowApp::WindowApp(uint32_t width, uint32_t height, const char* title)
    : winWidth(width), winHeight(height) {
    if (!glfwInit()) throw glfwFailure("Failed to initialize GLFW");
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    window = glfwCreateWindow(static_cast<int>(width), static_cast<int>(height),
                              title, nullptr, nullptr);
    if (!window) {
        const std::runtime_error error = glfwFailure("Failed to create the window");
        glfwTerminate(); // the destructor does not run when the constructor throws
        throw error;
    }
    glfwSetWindowUserPointer(window, this);
    glfwSetFramebufferSizeCallback(window, framebufferResizeCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorPosCallback);
    glfwSetScrollCallback(window, scrollCallback);
}

WindowApp::~WindowApp() {
    if (window) glfwDestroyWindow(window);
    glfwTerminate();
}

bool WindowApp::shouldClose() const { return glfwWindowShouldClose(window); }
void WindowApp::pollEvents()        { glfwPollEvents(); }
void WindowApp::requestClose()      { glfwSetWindowShouldClose(window, GLFW_TRUE); }

void WindowApp::consumeMouseDelta(double& dx, double& dy) {
    if (!haveLastMouse) { dx = 0.0; dy = 0.0; return; }
    dx = mouseX - lastMouseX;
    dy = mouseY - lastMouseY;
    lastMouseX = mouseX;
    lastMouseY = mouseY;
}

double WindowApp::consumeScroll() {
    double s = scrollAccum;
    scrollAccum = 0.0;
    return s;
}

bool WindowApp::consumeResized() {
    bool r = resized;
    resized = false;
    return r;
}

bool WindowApp::consumeDoubleClick(double& x, double& y) {
    if (!doubleClickPending) return false;
    doubleClickPending = false;
    x = dcX;
    y = dcY;
    return true;
}

void WindowApp::framebufferResizeCallback(GLFWwindow* w, int width, int height) {
    auto* self = static_cast<WindowApp*>(glfwGetWindowUserPointer(w));
    self->resized   = true;
    self->winWidth  = static_cast<uint32_t>(width < 0 ? 0 : width);
    self->winHeight = static_cast<uint32_t>(height < 0 ? 0 : height);
}

void WindowApp::mouseButtonCallback(GLFWwindow* w, int button, int action, int) {
    auto* self = static_cast<WindowApp*>(glfwGetWindowUserPointer(w));
    if (button >= 0 && button < 8)
        self->mouseButtons[button] = (action != GLFW_RELEASE);

    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        double t = glfwGetTime();
        if (t - self->lastClickTime < 0.35 &&
            std::abs(self->mouseX - self->lastClickX) < 5.0 &&
            std::abs(self->mouseY - self->lastClickY) < 5.0) {
            self->doubleClickPending = true;
            self->dcX = self->mouseX;
            self->dcY = self->mouseY;
        }
        self->lastClickTime = t;
        self->lastClickX = self->mouseX;
        self->lastClickY = self->mouseY;
    }
}

void WindowApp::cursorPosCallback(GLFWwindow* w, double x, double y) {
    auto* self = static_cast<WindowApp*>(glfwGetWindowUserPointer(w));
    if (!self->haveLastMouse) {
        self->lastMouseX = x;
        self->lastMouseY = y;
        self->haveLastMouse = true;
    }
    self->mouseX = x;
    self->mouseY = y;
}

void WindowApp::scrollCallback(GLFWwindow* w, double, double yoff) {
    auto* self = static_cast<WindowApp*>(glfwGetWindowUserPointer(w));
    self->scrollAccum += yoff;
}
