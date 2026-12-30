#include "core/layout.hpp"

#include <catch2/catch_test_macros.hpp>
#include <set>

using namespace memtest::core;
using memtest::kPageBytes;

TEST_CASE("parts are page aligned and cover the whole")
{
    constexpr Extent whole{kPageBytes * 8, kPageBytes * 103};
    std::size_t next = whole.offset;
    for (std::size_t i = 0; i < 10; ++i)
    {
        const Extent part = split(whole, 10, i);
        CHECK(part.offset == next);
        CHECK(part.offset % kPageBytes == 0);
        CHECK(part.bytes % kPageBytes == 0);
        next += part.bytes;
    }
    CHECK(next == whole.offset + whole.bytes);
}

TEST_CASE("a region smaller than a window has one window")
{
    CHECK(window_count(100, 1000) == 1);
    CHECK(window_count(3500, 1000) == 3);
}

TEST_CASE("consecutive loops visit every window once")
{
    for (const std::size_t windows : {1U, 2U, 7U, 32U})
    {
        std::set<std::size_t> seen;
        for (std::uint64_t loop = 5; loop < 5 + windows; ++loop)
        {
            seen.insert(window_index(99, loop, "march", windows));
        }
        CHECK(seen.size() == windows);
        CHECK(*seen.rbegin() == windows - 1);
    }
}
