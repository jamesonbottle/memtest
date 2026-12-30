#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>

namespace memtest
{

inline constexpr std::size_t kLineBytes = 64;
inline constexpr std::size_t kPageBytes = 4096;

struct WordPair
{
    std::uint64_t low;
    std::uint64_t high;

    friend bool operator==(const WordPair &, const WordPair &) = default;
};

enum class CopyKind
{
    library,
    rep_movsb,
    streaming,
};

// Every access a test makes to the region. Pointers to pairs are 16-byte aligned, and so are
// both ends of a copy, whose size is a multiple of 16.
template <typename T>
concept MemoryOps = requires(T ops, std::uint64_t *target, const std::uint64_t *source, std::uint64_t value,
                             WordPair pair, std::size_t bytes, CopyKind kind) {
    { ops.load(source) } -> std::same_as<std::uint64_t>;
    { ops.load_pair(source) } -> std::same_as<WordPair>;
    ops.store(target, value);
    ops.stream(target, value);
    ops.stream_pair(target, pair);
    ops.flush_line(source);
    ops.fence();
    ops.copy(target, source, bytes, kind);
};

} // namespace memtest
