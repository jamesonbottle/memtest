#pragma once

#include "contracts/memory_ops.hpp"

#include <cstring>
#include <intrin.h>

namespace memtest::kernels
{

enum class FlushInstruction
{
    clflush,
    clflushopt,
};

// CPUID leaf 7, sub-leaf 0, EBX bit 23 reports CLFLUSHOPT.
inline FlushInstruction best_flush_instruction()
{
    constexpr int kFeatureLeaf = 7;
    constexpr int kClflushoptBit = 1 << 23;
    int registers[4]{};
    __cpuid(registers, 0);
    if (registers[0] < kFeatureLeaf)
    {
        return FlushInstruction::clflush;
    }
    __cpuidex(registers, kFeatureLeaf, 0);
    return (registers[1] & kClflushoptBit) != 0 ? FlushInstruction::clflushopt : FlushInstruction::clflush;
}

// Loads and cached stores are volatile and the rest are intrinsics, so none is removed or forwarded.
template <FlushInstruction Flush> struct X64Ops
{
    static std::uint64_t load(const std::uint64_t *source)
    {
        return *static_cast<const volatile std::uint64_t *>(source);
    }

    static WordPair load_pair(const std::uint64_t *source)
    {
        const __m128i value = _mm_load_si128(reinterpret_cast<const __m128i *>(source));
        _ReadWriteBarrier();
        return {static_cast<std::uint64_t>(_mm_cvtsi128_si64(value)),
                static_cast<std::uint64_t>(_mm_cvtsi128_si64(_mm_unpackhi_epi64(value, value)))};
    }

    static void store(std::uint64_t *target, std::uint64_t value)
    {
        *static_cast<volatile std::uint64_t *>(target) = value;
    }

    static void stream(std::uint64_t *target, std::uint64_t value)
    {
        _mm_stream_si64(reinterpret_cast<long long *>(target), static_cast<long long>(value));
    }

    static void stream_pair(std::uint64_t *target, WordPair pair)
    {
        _mm_stream_si128(reinterpret_cast<__m128i *>(target),
                         _mm_set_epi64x(static_cast<long long>(pair.high), static_cast<long long>(pair.low)));
    }

    static void flush_line(const void *line)
    {
        if constexpr (Flush == FlushInstruction::clflushopt)
        {
            _mm_clflushopt(const_cast<void *>(line));
        }
        else
        {
            _mm_clflush(line);
        }
    }

    // Also orders CLFLUSHOPT and streaming stores.
    static void fence()
    {
        _mm_mfence();
    }

    static void copy(std::uint64_t *target, const std::uint64_t *source, std::size_t bytes, CopyKind kind)
    {
        _ReadWriteBarrier();
        switch (kind)
        {
        case CopyKind::library:
            std::memcpy(target, source, bytes);
            break;
        case CopyKind::rep_movsb:
            __movsb(reinterpret_cast<unsigned char *>(target),
                    reinterpret_cast<const unsigned char *>(source), bytes);
            break;
        case CopyKind::streaming: {
            auto *to = reinterpret_cast<__m128i *>(target);
            const auto *from = reinterpret_cast<const __m128i *>(source);
            for (std::size_t i = 0; i < bytes / sizeof(__m128i); ++i)
            {
                _mm_stream_si128(to + i, _mm_load_si128(from + i));
            }
            break;
        }
        }
        _ReadWriteBarrier();
    }
};

static_assert(MemoryOps<X64Ops<FlushInstruction::clflush>>);
static_assert(MemoryOps<X64Ops<FlushInstruction::clflushopt>>);

} // namespace memtest::kernels
