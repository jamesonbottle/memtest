#include "platform/locked_region.hpp"

#include <algorithm>
#include <utility>
#include <windows.h>

namespace memtest::platform
{
namespace
{

std::unexpected<AllocationError> failure(AllocationStep step, DWORD code = GetLastError())
{
    return std::unexpected(AllocationError{step, code});
}

bool grow_working_set(std::size_t bytes, std::size_t slack)
{
    return SetProcessWorkingSetSizeEx(GetCurrentProcess(), bytes + slack, bytes + 2 * slack,
                                      QUOTA_LIMITS_HARDWS_MIN_DISABLE | QUOTA_LIMITS_HARDWS_MAX_DISABLE) !=
           FALSE;
}

} // namespace

std::expected<LockedRegion, AllocationError> LockedRegion::allocate(std::size_t bytes, const Config &config,
                                                                    const std::stop_token &stop)
{
    auto *base =
        static_cast<std::byte *>(VirtualAlloc(nullptr, bytes, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
    if (base == nullptr)
    {
        return failure(AllocationStep::reserve);
    }
    LockedRegion region(base);

    const auto slack = static_cast<std::size_t>(config.working_set_slack_bytes);
    if (!grow_working_set(bytes, slack))
    {
        return failure(AllocationStep::working_set);
    }

    const auto chunk = static_cast<std::size_t>(config.lock_chunk_bytes);
    DWORD lock_error = ERROR_SUCCESS;
    while (region.locked_ < bytes)
    {
        if (stop.stop_requested())
        {
            return failure(AllocationStep::cancelled, ERROR_SUCCESS);
        }
        const std::size_t next = std::min(chunk, bytes - region.locked_);
        if (!VirtualLock(base + region.locked_, next))
        {
            lock_error = GetLastError();
            break;
        }
        region.locked_ += next;
    }

    if (region.locked_ < std::min<std::size_t>(bytes, static_cast<std::size_t>(config.min_test_bytes)))
    {
        return failure(AllocationStep::lock, lock_error);
    }
    return region;
}

LockedRegion::LockedRegion(LockedRegion &&other) noexcept
    : base_(std::exchange(other.base_, nullptr)), locked_(std::exchange(other.locked_, 0))
{
}

LockedRegion &LockedRegion::operator=(LockedRegion &&other) noexcept
{
    std::swap(base_, other.base_);
    std::swap(locked_, other.locked_);
    return *this;
}

LockedRegion::~LockedRegion()
{
    // Releasing the allocation also unlocks its pages.
    if (base_ != nullptr)
    {
        VirtualFree(base_, 0, MEM_RELEASE);
    }
}

} // namespace memtest::platform
