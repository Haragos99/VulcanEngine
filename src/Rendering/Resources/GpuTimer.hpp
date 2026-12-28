#pragma once
// -----------------------------------------------------------------------------
// GpuTimer: measures how long the GPU spends on each part of a frame, using
// timestamp queries. Results arrive a few frames late, because a frame is read
// back only once the GPU has finished it, so measuring never stalls anything.
// -----------------------------------------------------------------------------
#include "DebugUtils.hpp"
#include "RenderTypes.hpp"
#include "VulkanDevice.hpp"

#include <array>
#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

struct GpuTiming {
    std::string name;
    float       milliseconds = 0.0f;
};

class GpuTimer {
public:
    explicit GpuTimer(const VulkanDevice& device);
    ~GpuTimer();

    GpuTimer(const GpuTimer&)            = delete;
    GpuTimer& operator=(const GpuTimer&) = delete;

    // Collects the frame slot's previous results and resets its queries. The
    // slot's fence must have signalled. Call outside of rendering.
    void beginFrame(VkCommandBuffer cmd, uint32_t frame);

    // Times the commands recorded during its lifetime and labels them for
    // RenderDoc. Scopes may nest.
    class Scope {
    public:
        Scope(GpuTimer& timer, VkCommandBuffer cmd, const char* name);
        ~Scope();

        Scope(const Scope&)            = delete;
        Scope& operator=(const Scope&) = delete;

    private:
        vkdebug::ScopedLabel label_;
        GpuTimer&            timer_;
        VkCommandBuffer      cmd_;
        uint32_t             endQuery_;
    };

    // Averages over about half a second, in the order the scopes were opened.
    // Empty until the first average is ready, or if the GPU has no timestamps.
    const std::vector<GpuTiming>& timings() const { return timings_; }

private:
    static constexpr uint32_t kMaxScopes = 16;
    static constexpr uint32_t kNoQuery   = UINT32_MAX;

    struct Frame {
        VkQueryPool              pool = VK_NULL_HANDLE; // two queries per scope
        std::vector<std::string> names;
    };

    // Returns the scope's end query, or kNoQuery if it is not measured.
    uint32_t beginScope(VkCommandBuffer cmd, const char* name);
    void     endScope(VkCommandBuffer cmd, uint32_t endQuery) const;
    void     collect(const Frame& frame);

    const VulkanDevice& device_;
    float               nsPerTick_ = 0.0f;
    uint64_t            tickMask_  = 0; // 0 = the queue has no timestamps

    std::array<Frame, kMaxFramesInFlight> frames_{};
    uint32_t                              current_ = 0;

    std::vector<std::string>              sumNames_;
    std::vector<double>                   sums_; // milliseconds
    uint32_t                              samples_ = 0;
    std::chrono::steady_clock::time_point windowStart_{};
    std::vector<GpuTiming>                timings_;
};
