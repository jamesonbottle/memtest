#pragma once

#include "core/layout.hpp"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace memtest::core
{

struct PassOutcome
{
    Extent extent;
    bool compared_all_words; // false for fills and random spot checks
    bool cached;             // reads may have been served by the cache
    bool completed;          // false when the pass was stopped
};

// One saturating count of verified passes per page. Written by one thread, at the barrier.
class Coverage
{
  public:
    static constexpr std::uint8_t kLimit = 255;

    explicit Coverage(std::size_t region_bytes) : pages_(region_bytes / kPageBytes, 0)
    {
    }

    void record(const PassOutcome &pass)
    {
        if (!pass.compared_all_words || pass.cached || !pass.completed)
        {
            return;
        }
        const std::size_t first = pass.extent.offset / kPageBytes;
        for (std::size_t page = first; page < first + pass.extent.bytes / kPageBytes; ++page)
        {
            if (pages_[page] == 0)
            {
                ++verified_;
            }
            if (pages_[page] < kLimit)
            {
                ++pages_[page];
            }
        }
    }

    std::uint8_t minimum() const
    {
        return pages_.empty() ? std::uint8_t{0} : *std::min_element(pages_.begin(), pages_.end());
    }

    // Pages verified at least once, in whole percent, rounded down.
    unsigned verified_percent() const
    {
        return pages_.empty() ? 0U : static_cast<unsigned>(verified_ * 100 / pages_.size());
    }

  private:
    std::vector<std::uint8_t> pages_;
    std::size_t verified_ = 0;
};

} // namespace memtest::core
