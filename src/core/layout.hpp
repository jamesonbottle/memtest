#pragma once

#include "contracts/memory_ops.hpp"
#include "core/seeds.hpp"

#include <algorithm>
#include <string_view>

namespace memtest::core
{

// A page-aligned byte range of the region.
struct Extent
{
    std::size_t offset;
    std::size_t bytes;

    friend bool operator==(const Extent &, const Extent &) = default;
};

// Part index of `parts` equal page-aligned parts; the last one takes the remainder.
constexpr Extent split(Extent whole, std::size_t parts, std::size_t index)
{
    const std::size_t each = whole.bytes / kPageBytes / parts * kPageBytes;
    const std::size_t offset = whole.offset + index * each;
    return {offset, index + 1 == parts ? whole.offset + whole.bytes - offset : each};
}

constexpr std::size_t window_count(std::size_t region_bytes, std::size_t window_bytes)
{
    return std::max<std::size_t>(1, region_bytes / window_bytes);
}

// The window a test covers in a loop (loops start at 1). Consecutive loops visit every window.
constexpr std::size_t window_index(std::uint64_t run_seed, std::uint64_t loop, std::string_view test_id,
                                   std::size_t windows)
{
    const std::uint64_t first = derive(run_seed, fnv1a64(test_id)) % windows;
    return static_cast<std::size_t>((first + (loop - 1) % windows) % windows);
}

} // namespace memtest::core
