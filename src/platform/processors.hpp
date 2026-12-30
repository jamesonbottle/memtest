#pragma once

#include <cstdint>
#include <vector>

namespace memtest::platform
{

struct LogicalProcessor
{
    std::uint16_t group;
    std::uint8_t number;
};

// Active logical processors of all processor groups, in group order. Empty on failure.
std::vector<LogicalProcessor> logical_processors();

bool pin_current_thread(LogicalProcessor processor);

} // namespace memtest::platform
