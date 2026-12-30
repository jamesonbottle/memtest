#include "core/coverage.hpp"

#include <catch2/catch_test_macros.hpp>

using memtest::kPageBytes;
using memtest::core::Coverage;
using memtest::core::PassOutcome;

TEST_CASE("only completed uncached verify passes count")
{
    Coverage coverage(4 * kPageBytes);
    const PassOutcome good{{0, 4 * kPageBytes}, true, false, true};

    coverage.record({good.extent, false, false, true});
    coverage.record({good.extent, true, true, true});
    coverage.record({good.extent, true, false, false});
    CHECK(coverage.verified_percent() == 0);

    coverage.record({{0, 2 * kPageBytes}, true, false, true});
    CHECK(coverage.minimum() == 0);
    CHECK(coverage.verified_percent() == 50);

    coverage.record(good);
    CHECK(coverage.minimum() == 1);
    CHECK(coverage.verified_percent() == 100);
}

TEST_CASE("coverage saturates at the limit")
{
    Coverage coverage(kPageBytes);
    for (int i = 0; i < 300; ++i)
    {
        coverage.record({{0, kPageBytes}, true, false, true});
    }
    CHECK(coverage.minimum() == Coverage::kLimit);
}
