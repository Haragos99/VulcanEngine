#include "DeletionQueue.hpp"
#include "RenderTypes.hpp"

#include <utility>

DeletionQueue::~DeletionQueue() {
    while (!entries_.empty()) runFront();
}

void DeletionQueue::push(std::function<void()> destroy) {
    entries_.push_back({frame_, std::move(destroy)});
}

void DeletionQueue::releaseFinished() {
    // Frame N reuses the slot of frame N - kMaxFramesInFlight, so once that slot's
    // fence has signalled, that frame and all earlier ones are done.
    while (!entries_.empty() && entries_.front().frame + kMaxFramesInFlight <= frame_)
        runFront();
}

void DeletionQueue::runFront() {
    // Remove the entry first: destroying it may push new ones.
    const Entry entry = std::move(entries_.front());
    entries_.pop_front();
    entry.destroy();
}
