#include "contracts/target.hpp"
#include "ui/window.hpp"

#include <windows.h>

int WINAPI wWinMain(_In_ HINSTANCE instance, _In_opt_ HINSTANCE, _In_ PWSTR, _In_ int show_command)
{
    return memtest::ui::run_window(instance, show_command);
}
