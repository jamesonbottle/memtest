#pragma once

#include "contracts/memory_ops.hpp"

#include <map>
#include <span>
#include <utility>
#include <vector>

namespace memtest::testing
{

// MemoryOps over ordinary memory with injected defects. Faults are keyed by byte offset.
class FaultyMemory
{
  public:
    explicit FaultyMemory(std::span<std::uint64_t> region) : region_(region)
    {
    }

    // The bits in mask always read as the corresponding bits of value.
    void stick(std::size_t offset, std::uint64_t mask, std::uint64_t value)
    {
        stuck_[offset] = {mask, value};
    }

    // The next load returns the bits in mask inverted, and they stay inverted in memory.
    void flip_once(std::size_t offset, std::uint64_t mask)
    {
        flips_[offset] = mask;
    }

    // Accesses to offset reach the cell at target instead.
    void alias(std::size_t offset, std::size_t target)
    {
        aliases_[offset] = target;
    }

    std::uint64_t load(const std::uint64_t *source)
    {
        const std::size_t offset = offset_of(source);
        std::uint64_t &cell = cell_at(offset);
        if (const auto flip = flips_.find(offset); flip != flips_.end())
        {
            cell ^= flip->second;
            flips_.erase(flip);
        }
        if (const auto stuck = stuck_.find(offset); stuck != stuck_.end())
        {
            const auto [mask, value] = stuck->second;
            return (cell & ~mask) | (value & mask);
        }
        return cell;
    }

    WordPair load_pair(const std::uint64_t *source)
    {
        const std::uint64_t low = load(source);
        return {low, load(source + 1)};
    }

    void store(std::uint64_t *target, std::uint64_t value)
    {
        cell_at(offset_of(target)) = value;
    }

    void stream(std::uint64_t *target, std::uint64_t value)
    {
        store(target, value);
    }

    void stream_pair(std::uint64_t *target, WordPair pair)
    {
        store(target, pair.low);
        store(target + 1, pair.high);
    }

    void flush_line(const void *)
    {
    }

    void fence()
    {
    }

    void copy(std::uint64_t *target, const std::uint64_t *source, std::size_t bytes, CopyKind)
    {
        for (std::size_t i = 0; i < bytes / sizeof(std::uint64_t); ++i)
        {
            store(target + i, load(source + i));
        }
    }

  private:
    std::size_t offset_of(const std::uint64_t *word) const
    {
        return static_cast<std::size_t>(word - region_.data()) * sizeof(std::uint64_t);
    }

    std::uint64_t &cell_at(std::size_t offset)
    {
        const auto alias = aliases_.find(offset);
        return region_[(alias == aliases_.end() ? offset : alias->second) / sizeof(std::uint64_t)];
    }

    std::span<std::uint64_t> region_;
    std::map<std::size_t, std::pair<std::uint64_t, std::uint64_t>> stuck_;
    std::map<std::size_t, std::uint64_t> flips_;
    std::map<std::size_t, std::size_t> aliases_;
};

static_assert(MemoryOps<FaultyMemory>);

} // namespace memtest::testing
