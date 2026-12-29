#pragma once
// -----------------------------------------------------------------------------
// DeletionQueue: postpones destroying GPU resources until no frame in flight can
// still be using them. The CPU records ahead of the GPU, so a resource dropped
// now may still be read by frames that were already submitted.
// -----------------------------------------------------------------------------
#include <cstdint>
#include <deque>
#include <functional>

class DeletionQueue {
public:
    DeletionQueue() = default;
    ~DeletionQueue(); // runs everything left; the device must be idle

    DeletionQueue(const DeletionQueue&)            = delete;
    DeletionQueue& operator=(const DeletionQueue&) = delete;

    // `destroy` runs once the frame being built now has finished on the GPU.
    void push(std::function<void()> destroy);

    // Call after waiting for the fence of the frame slot about to be reused.
    void releaseFinished();
    // Call after submitting a frame: later pushes belong to the next one.
    void frameSubmitted() { ++frame_; }

private:
    struct Entry {
        uint64_t              frame; // last frame that may use the resource
        std::function<void()> destroy;
    };

    void runFront();

    std::deque<Entry> entries_; // oldest first
    uint64_t          frame_ = 0; // the frame being built
};
