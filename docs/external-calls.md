# External calls

Every OS call and intrinsic the program uses.

| Call | Library | Used in | Purpose |
|---|---|---|---|
| `RegisterClassExW`, `CreateWindowExW`, `ShowWindow`, `SetWindowPos` | user32 | `ui/window.cpp` | main window |
| `GetMessageW`, `TranslateMessage`, `DispatchMessageW`, `DefWindowProcW`, `PostQuitMessage` | user32 | `ui/window.cpp` | message loop |
| `LoadCursorW`, `GetSysColorBrush` | user32 | `ui/window.cpp` | window class resources |
| `GetDpiForWindow`, `AdjustWindowRectExForDpi` | user32 | `ui/window.cpp` | DPI scaling |
| `MulDiv` | kernel32 | `ui/window.cpp` | DPI scaling |
