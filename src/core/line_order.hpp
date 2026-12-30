#pragma once

#include "core/seeds.hpp"

#include <algorithm>
#include <bit>
#include <cstddef>
#include <optional>

namespace memtest::core
{

enum class OrderKind
{
    sequential,
    reverse,
    bit_reversed,
    gray,
    butterfly,
    random,
    stride,
};

// A permutation of the lines [0, count), addressed by position so that a walk can be cut into
// pieces. Walking the positions downwards gives the exact reverse order.
class LineOrder
{
  public:
    // count is at least 1. The key matters to random only, the stride (in lines, at least 1) to
    // stride only.
    constexpr LineOrder(OrderKind kind, std::size_t count, std::uint64_t key = 0, std::size_t stride = 1)
        : kind_(kind), count_(count), key_(key), stride_(stride), bits_(std::bit_width(count - 1))
    {
    }

    // Bit-reversed and Gray walk a power of two and leave the positions beyond count empty.
    constexpr std::size_t positions() const
    {
        const bool padded = kind_ == OrderKind::bit_reversed || kind_ == OrderKind::gray;
        return padded ? std::size_t{1} << bits_ : count_;
    }

    constexpr std::optional<std::size_t> line(std::size_t position) const
    {
        const std::size_t value = permute(position);
        if (value >= count_)
        {
            return std::nullopt;
        }
        return value;
    }

  private:
    static constexpr int kRandomRounds = 3;

    constexpr std::size_t permute(std::size_t k) const
    {
        switch (kind_)
        {
        case OrderKind::sequential:
            return k;
        case OrderKind::reverse:
            return count_ - 1 - k;
        case OrderKind::bit_reversed:
            return reverse_bits(k);
        case OrderKind::gray:
            return k ^ (k >> 1);
        case OrderKind::butterfly:
            return k % 2 == 0 ? k / 2 : count_ - 1 - k / 2;
        case OrderKind::random:
            return shuffled(k);
        case OrderKind::stride:
            return strided(k);
        }
        return count_;
    }

    constexpr std::size_t reverse_bits(std::size_t k) const
    {
        std::size_t result = 0;
        for (int bit = 0; bit < bits_; ++bit)
        {
            result = (result << 1) | ((k >> bit) & 1);
        }
        return result;
    }

    // Each step is a bijection on bits_ bits, so repeating while out of range stays one on count_.
    constexpr std::size_t shuffled(std::size_t k) const
    {
        const std::uint64_t mask = (std::uint64_t{1} << bits_) - 1;
        const int shift = std::max(1, bits_ / 2);
        std::uint64_t value = k;
        do
        {
            for (int round = 0; round < kRandomRounds; ++round)
            {
                const std::uint64_t round_key = derive(key_, static_cast<std::uint64_t>(round));
                value ^= round_key & mask;
                value = (value * ((round_key >> 32) | 1)) & mask;
                value ^= value >> shift;
            }
        } while (value >= count_);
        return static_cast<std::size_t>(value);
    }

    // Columns 0 .. stride-1; the first count % stride of them hold one line more.
    constexpr std::size_t strided(std::size_t k) const
    {
        const std::size_t rows = count_ / stride_;
        const std::size_t longer = count_ % stride_;
        const std::size_t in_longer = longer * (rows + 1);
        if (k < in_longer)
        {
            return k / (rows + 1) + (k % (rows + 1)) * stride_;
        }
        const std::size_t rest = k - in_longer;
        return longer + rest / rows + (rest % rows) * stride_;
    }

    OrderKind kind_;
    std::size_t count_;
    std::uint64_t key_;
    std::size_t stride_;
    int bits_;
};

} // namespace memtest::core
