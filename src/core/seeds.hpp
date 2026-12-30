#pragma once

#include <cstdint>
#include <string_view>

namespace memtest::core
{

inline constexpr std::uint64_t kGoldenGamma = 0x9E3779B97F4A7C15ULL;
inline constexpr std::uint64_t kMixMultiplier1 = 0xBF58476D1CE4E5B9ULL;
inline constexpr std::uint64_t kMixMultiplier2 = 0x94D049BB133111EBULL;
inline constexpr std::uint64_t kFnvOffset = 0xCBF29CE484222325ULL;
inline constexpr std::uint64_t kFnvPrime = 0x00000100000001B3ULL;

// Sub-streams of a test seed. Changing a value changes the data of every test.
enum class Stream : std::uint64_t
{
    data = 1,
    order = 2,
    choice = 3,
};

// SplitMix64 finalizer.
constexpr std::uint64_t mix64(std::uint64_t z)
{
    z = (z ^ (z >> 30)) * kMixMultiplier1;
    z = (z ^ (z >> 27)) * kMixMultiplier2;
    return z ^ (z >> 31);
}

constexpr std::uint64_t derive(std::uint64_t key, std::uint64_t n)
{
    return mix64(key + (n + 1) * kGoldenGamma);
}

constexpr std::uint64_t fnv1a64(std::string_view text)
{
    std::uint64_t hash = kFnvOffset;
    for (const char c : text)
    {
        hash = (hash ^ static_cast<unsigned char>(c)) * kFnvPrime;
    }
    return hash;
}

constexpr std::uint64_t loop_seed(std::uint64_t run_seed, std::uint64_t loop)
{
    return derive(run_seed, loop);
}

constexpr std::uint64_t test_seed(std::uint64_t run_seed, std::uint64_t loop, std::string_view test_id)
{
    return derive(loop_seed(run_seed, loop), fnv1a64(test_id));
}

constexpr std::uint64_t stream_seed(std::uint64_t test, Stream stream)
{
    return derive(test, static_cast<std::uint64_t>(stream));
}

constexpr std::uint64_t data_key(std::uint64_t test, std::uint64_t pass)
{
    return derive(stream_seed(test, Stream::data), pass);
}

// The seeded word at a byte offset of the region. Independent of the thread that asks.
constexpr std::uint64_t data_word(std::uint64_t key, std::uint64_t offset)
{
    return derive(key, offset / sizeof(std::uint64_t));
}

constexpr std::uint64_t order_key(std::uint64_t test, std::uint64_t thread, std::uint64_t pass)
{
    return derive(derive(stream_seed(test, Stream::order), thread), pass);
}

constexpr std::uint64_t choice(std::uint64_t test, std::uint64_t n)
{
    return derive(stream_seed(test, Stream::choice), n);
}

} // namespace memtest::core
