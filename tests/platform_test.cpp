#include "contracts/memory_ops.hpp"
#include "contracts/target.hpp"
#include "kernels/x64_ops.hpp"
#include "platform/locked_region.hpp"
#include "platform/processors.hpp"

#include <atomic>
#include <catch2/catch_test_macros.hpp>
#include <chrono>
#include <iostream>
#include <thread>
#include <vector>

namespace
{

using memtest::Config;
using memtest::kMiB;
using memtest::platform::LockedRegion;

constexpr std::size_t kRegionBytes = 256 * kMiB;
constexpr std::size_t kImpossibleBytes = std::size_t{1} << 50;
using Ops = memtest::kernels::X64Ops<memtest::kernels::FlushInstruction::clflush>;

// Runs work(first word, word count) on one pinned thread per processor and returns GiB/s.
template <typename Work> double throughput(std::span<std::byte> region, Work work)
{
    const auto processors = memtest::platform::logical_processors();
    const std::size_t slice = region.size() / processors.size() / memtest::kPageBytes * memtest::kPageBytes;
    std::atomic<std::size_t> unpinned = 0;
    const auto start = std::chrono::steady_clock::now();
    {
        std::vector<std::jthread> threads;
        for (std::size_t t = 0; t < processors.size(); ++t)
        {
            threads.emplace_back([&, t] {
                unpinned += memtest::platform::pin_current_thread(processors[t]) ? 0 : 1;
                work(reinterpret_cast<std::uint64_t *>(region.data() + t * slice),
                     slice / sizeof(std::uint64_t));
            });
        }
    }
    const std::chrono::duration<double> seconds = std::chrono::steady_clock::now() - start;
    CHECK(unpinned == 0);
    return static_cast<double>(slice * processors.size()) / (1024.0 * kMiB) / seconds.count();
}

} // namespace

TEST_CASE("memory is locked and measured")
{
    const auto region = LockedRegion::allocate(kRegionBytes, Config{}, {});
    REQUIRE(region.has_value());
    REQUIRE(region->bytes().size() == kRegionBytes);

    const double write = throughput(region->bytes(), [](std::uint64_t *words, std::size_t count) {
        for (std::size_t i = 0; i < count; ++i)
        {
            Ops::stream(words + i, i);
        }
        Ops::fence();
    });
    std::atomic<std::size_t> wrong = 0;
    const double read = throughput(region->bytes(), [&](std::uint64_t *words, std::size_t count) {
        std::size_t mismatches = 0;
        for (std::size_t i = 0; i < count; ++i)
        {
            mismatches += Ops::load(words + i) != i;
        }
        wrong += mismatches;
    });
    CHECK(wrong == 0);

    std::cout << "processors " << memtest::platform::logical_processors().size() << ", locked "
              << region->bytes().size() / kMiB << " MiB, stream write " << write << " GiB/s, read " << read
              << " GiB/s\n";
}

TEST_CASE("an impossible request fails at a named step")
{
    const auto region = LockedRegion::allocate(kImpossibleBytes, Config{}, {});

    REQUIRE_FALSE(region.has_value());
    CHECK(region.error().step == memtest::platform::AllocationStep::reserve);
    CHECK(region.error().code != 0);
}

TEST_CASE("a stop request cancels allocation")
{
    std::stop_source source;
    source.request_stop();

    const auto region = LockedRegion::allocate(kRegionBytes, Config{}, source.get_token());

    REQUIRE_FALSE(region.has_value());
    CHECK(region.error().step == memtest::platform::AllocationStep::cancelled);
}
