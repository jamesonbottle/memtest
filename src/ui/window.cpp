#include "ui/window.hpp"

namespace memtest::ui
{
namespace
{

constexpr wchar_t kClassName[] = L"memtest.main";
constexpr wchar_t kTitle[] = L"memtest";
constexpr int kClientWidth = 520;  // at 96 DPI
constexpr int kClientHeight = 240; // at 96 DPI
constexpr DWORD kStyle = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
constexpr int kCannotRunExitCode = 2;

SIZE window_size(UINT dpi)
{
    const auto scale = [dpi](int value) {
        return MulDiv(value, static_cast<int>(dpi), USER_DEFAULT_SCREEN_DPI);
    };
    RECT rect{0, 0, scale(kClientWidth), scale(kClientHeight)};
    AdjustWindowRectExForDpi(&rect, kStyle, FALSE, 0, dpi);
    return {rect.right - rect.left, rect.bottom - rect.top};
}

void resize_for_dpi(HWND window, UINT dpi, int x, int y, UINT flags)
{
    const SIZE size = window_size(dpi);
    SetWindowPos(window, nullptr, x, y, size.cx, size.cy, SWP_NOZORDER | SWP_NOACTIVATE | flags);
}

LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    switch (message)
    {
    case WM_DPICHANGED: {
        const auto *suggested = reinterpret_cast<const RECT *>(lparam);
        resize_for_dpi(window, HIWORD(wparam), suggested->left, suggested->top, 0);
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcW(window, message, wparam, lparam);
    }
}

} // namespace

int run_window(HINSTANCE instance, int show_command)
{
    WNDCLASSEXW window_class{};
    window_class.cbSize = sizeof(window_class);
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    window_class.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
    window_class.lpszClassName = kClassName;
    if (RegisterClassExW(&window_class) == 0)
    {
        return kCannotRunExitCode;
    }

    const HWND window = CreateWindowExW(0, kClassName, kTitle, kStyle, CW_USEDEFAULT, CW_USEDEFAULT,
                                        CW_USEDEFAULT, CW_USEDEFAULT, nullptr, nullptr, instance, nullptr);
    if (window == nullptr)
    {
        return kCannotRunExitCode;
    }
    resize_for_dpi(window, GetDpiForWindow(window), 0, 0, SWP_NOMOVE);
    ShowWindow(window, show_command);

    MSG message{};
    BOOL result = 0;
    while ((result = GetMessageW(&message, nullptr, 0, 0)) > 0)
    {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return result == 0 ? static_cast<int>(message.wParam) : kCannotRunExitCode;
}

} // namespace memtest::ui
