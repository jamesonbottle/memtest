#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>

namespace memtest
{

inline constexpr std::uint64_t kMiB = 1024ULL * 1024ULL;

struct Config
{
    std::uint64_t held_back_bytes = 512 * kMiB;
    std::uint64_t min_test_bytes = 64 * kMiB;
    std::uint64_t window_bytes = 1024 * kMiB;
    std::uint64_t lock_chunk_bytes = 64 * kMiB;
    std::uint64_t working_set_slack_bytes = 64 * kMiB;
    std::chrono::milliseconds status_refresh{500};
    std::chrono::milliseconds memory_refresh{1000};
    std::chrono::milliseconds stop_latency_limit{200};
    std::size_t detailed_error_limit = 1000;
};

} // namespace memtest
