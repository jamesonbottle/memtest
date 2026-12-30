#pragma once

#include <windows.h>

namespace memtest::ui
{

// Shows the main window and runs its message loop. Returns the process exit code.
int run_window(HINSTANCE instance, int show_command);

} // namespace memtest::ui
