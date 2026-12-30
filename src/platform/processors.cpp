#include "platform/processors.hpp"

#include <cstddef>
#include <windows.h>

namespace memtest::platform
{

std::vector<LogicalProcessor> logical_processors()
{
    DWORD length = 0;
    GetLogicalProcessorInformationEx(RelationGroup, nullptr, &length);
    if (GetLastError() != ERROR_INSUFFICIENT_BUFFER)
    {
        return {};
    }
    std::vector<std::byte> buffer(length);
    auto *info = reinterpret_cast<SYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX *>(buffer.data());
    if (!GetLogicalProcessorInformationEx(RelationGroup, info, &length))
    {
        return {};
    }

    std::vector<LogicalProcessor> processors;
    for (WORD group = 0; group < info->Group.ActiveGroupCount; ++group)
    {
        const KAFFINITY mask = info->Group.GroupInfo[group].ActiveProcessorMask;
        for (unsigned number = 0; number < sizeof(mask) * 8; ++number)
        {
            if ((mask >> number) & 1)
            {
                processors.push_back({group, static_cast<std::uint8_t>(number)});
            }
        }
    }
    return processors;
}

bool pin_current_thread(LogicalProcessor processor)
{
    GROUP_AFFINITY affinity{};
    affinity.Group = processor.group;
    affinity.Mask = KAFFINITY{1} << processor.number;
    return SetThreadGroupAffinity(GetCurrentThread(), &affinity, nullptr) != FALSE;
}

} // namespace memtest::platform
