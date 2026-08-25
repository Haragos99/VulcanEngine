#pragma once
// -----------------------------------------------------------------------------
// FrameTimer: measures the wall-clock delta between two frames. Split out of the
// Engine so the loop has no timing logic of its own.
// -----------------------------------------------------------------------------
#include <chrono>

class FrameTimer {
public:
    float tick() {
        const auto now = std::chrono::high_resolution_clock::now();
        const std::chrono::duration<float> elapsed = now - previous_;
        previous_ = now;
        return elapsed.count();
    }

private:
    std::chrono::high_resolution_clock::time_point previous_ =
        std::chrono::high_resolution_clock::now();
};
