#include "GpuTimer.hpp"
#include "VulkanUtils.hpp"

using namespace vkutil;

namespace {
constexpr std::chrono::milliseconds kAverageWindow{500};
}

GpuTimer::GpuTimer(const VulkanDevice& device) : device_(device) {
    uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(device_.physicalDevice(), &count, nullptr);
    std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(device_.physicalDevice(), &count, families.data());

    // A queue may count in fewer than 64 bits, or not support timestamps at all.
    const uint32_t bits = families[device_.graphicsFamily()].timestampValidBits;
    if (bits == 0) return;
    tickMask_ = bits >= 64 ? UINT64_MAX : (uint64_t{1} << bits) - 1;

    VkPhysicalDeviceProperties props{};
    vkGetPhysicalDeviceProperties(device_.physicalDevice(), &props);
    nsPerTick_ = props.limits.timestampPeriod;

    VkQueryPoolCreateInfo ci{};
    ci.sType      = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
    ci.queryType  = VK_QUERY_TYPE_TIMESTAMP;
    ci.queryCount = kMaxScopes * 2;
    for (size_t i = 0; i < frames_.size(); ++i) {
        check(vkCreateQueryPool(device_.handle(), &ci, nullptr, &frames_[i].pool),
              "vkCreateQueryPool(timestamps)");
        vkdebug::setName(device_.handle(), frames_[i].pool,
                         "Timestamps, frame " + std::to_string(i));
    }
}

GpuTimer::~GpuTimer() {
    for (const Frame& f : frames_)
        if (f.pool) vkDestroyQueryPool(device_.handle(), f.pool, nullptr);
}

void GpuTimer::beginFrame(VkCommandBuffer cmd, uint32_t frame) {
    if (tickMask_ == 0) return;
    current_ = frame;
    collect(frames_[current_]);
    frames_[current_].names.clear();
    vkCmdResetQueryPool(cmd, frames_[current_].pool, 0, kMaxScopes * 2);
}

uint32_t GpuTimer::beginScope(VkCommandBuffer cmd, const char* name) {
    Frame& frame = frames_[current_];
    if (tickMask_ == 0 || frame.names.size() == kMaxScopes) return kNoQuery;

    const uint32_t query = static_cast<uint32_t>(frame.names.size()) * 2;
    frame.names.emplace_back(name);
    // ALL_COMMANDS writes the time once all earlier work is done. Neighbouring
    // passes overlap on the GPU; this way the overlap is not counted twice.
    vkCmdWriteTimestamp2(cmd, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, frame.pool, query);
    return query + 1;
}

void GpuTimer::endScope(VkCommandBuffer cmd, uint32_t endQuery) const {
    if (endQuery == kNoQuery) return;
    vkCmdWriteTimestamp2(cmd, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, frames_[current_].pool,
                         endQuery);
}

void GpuTimer::collect(const Frame& frame) {
    if (frame.names.empty()) return; // first use of this slot

    std::array<uint64_t, kMaxScopes * 2> ticks{};
    const uint32_t count  = static_cast<uint32_t>(frame.names.size()) * 2;
    const VkResult result = vkGetQueryPoolResults(
        device_.handle(), frame.pool, 0, count, count * sizeof(uint64_t), ticks.data(),
        sizeof(uint64_t), VK_QUERY_RESULT_64_BIT);
    if (result == VK_NOT_READY) return; // drop this sample instead of waiting
    check(result, "vkGetQueryPoolResults(timestamps)");

    // Another set of passes (the render mode changed): start a new average.
    const auto now = std::chrono::steady_clock::now();
    if (frame.names != sumNames_) {
        sumNames_    = frame.names;
        samples_     = 0;
        windowStart_ = now;
        sums_.assign(sumNames_.size(), 0.0);
    }

    // Masking the difference also handles a counter that wrapped around.
    for (size_t i = 0; i < sums_.size(); ++i)
        sums_[i] += static_cast<double>((ticks[i * 2 + 1] - ticks[i * 2]) & tickMask_) *
                    nsPerTick_ * 1e-6;
    ++samples_;

    if (now - windowStart_ < kAverageWindow) return;
    timings_.clear();
    for (size_t i = 0; i < sums_.size(); ++i) {
        timings_.push_back({sumNames_[i], static_cast<float>(sums_[i] / samples_)});
        sums_[i] = 0.0;
    }
    samples_     = 0;
    windowStart_ = now;
}

GpuTimer::Scope::Scope(GpuTimer& timer, VkCommandBuffer cmd, const char* name)
    : label_(cmd, name), timer_(timer), cmd_(cmd), endQuery_(timer.beginScope(cmd, name)) {}

GpuTimer::Scope::~Scope() {
    timer_.endScope(cmd_, endQuery_);
}
