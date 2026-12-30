#include "contracts/config.hpp"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("default sizes are consistent")
{
    const memtest::Config config;

    CHECK(config.min_test_bytes < config.held_back_bytes);
    CHECK(config.min_test_bytes < config.window_bytes);
    CHECK(config.window_bytes % memtest::kMiB == 0);
}

TEST_CASE("stop latency limit is shorter than the status refresh")
{
    const memtest::Config config;

    CHECK(config.stop_latency_limit < config.status_refresh);
    CHECK(config.status_refresh <= config.memory_refresh);
}
