#pragma once

#include "contracts/config.hpp"

#include <cstddef>
#include <expected>
#include <span>
#include <stop_token>

namespace memtest::platform
{

enum class AllocationStep
{
    reserve,
    working_set,
    lock,
    cancelled,
};

struct AllocationError
{
    AllocationStep step;
    unsigned long code; // GetLastError value, 0 when cancelled
};

// Owns one contiguous allocation and the part of it that is locked in physical memory.
class LockedRegion
{
  public:
    // Locks as much of the request as the system allows, in chunks. A shortfall is not an error;
    // failing to lock the minimum test size is.
    static std::expected<LockedRegion, AllocationError> allocate(std::size_t bytes, const Config &config,
                                                                 const std::stop_token &stop);

    LockedRegion(LockedRegion &&other) noexcept;
    LockedRegion &operator=(LockedRegion &&other) noexcept;
    LockedRegion(const LockedRegion &) = delete;
    LockedRegion &operator=(const LockedRegion &) = delete;
    ~LockedRegion();

    // The locked part only.
    std::span<std::byte> bytes() const
    {
        return {base_, locked_};
    }

  private:
    explicit LockedRegion(std::byte *base) : base_(base)
    {
    }

    std::byte *base_ = nullptr;
    std::size_t locked_ = 0;
};

} // namespace memtest::platform
