# External calls

Every OS call and intrinsic the program uses.

| Call | Library | Used in | Purpose |
|---|---|---|---|
| `RegisterClassExW`, `CreateWindowExW`, `ShowWindow`, `SetWindowPos` | user32 | `ui/window.cpp` | main window |
| `GetMessageW`, `TranslateMessage`, `DispatchMessageW`, `DefWindowProcW`, `PostQuitMessage` | user32 | `ui/window.cpp` | message loop |
| `LoadCursorW`, `GetSysColorBrush` | user32 | `ui/window.cpp` | window class resources |
| `GetDpiForWindow`, `AdjustWindowRectExForDpi` | user32 | `ui/window.cpp` | DPI scaling |
| `MulDiv` | kernel32 | `ui/window.cpp` | DPI scaling |
| `__cpuid`, `__cpuidex` | intrinsic | `kernels/x64_ops.hpp` | flush instruction detection |
| `_mm_load_si128`, `_mm_cvtsi128_si64`, `_mm_unpackhi_epi64`, `_mm_set_epi64x` | intrinsic | `kernels/x64_ops.hpp` | 16-byte access |
| `_mm_stream_si64`, `_mm_stream_si128` | intrinsic | `kernels/x64_ops.hpp` | streaming stores |
| `_mm_clflush`, `_mm_clflushopt`, `_mm_mfence` | intrinsic | `kernels/x64_ops.hpp` | flush and fence |
| `__movsb`, `_ReadWriteBarrier` | intrinsic | `kernels/x64_ops.hpp` | copy and compiler ordering |
| `VirtualAlloc`, `VirtualLock`, `VirtualFree` | kernel32 | `platform/locked_region.cpp` | region |
| `SetProcessWorkingSetSizeEx`, `GetCurrentProcess`, `GetLastError` | kernel32 | `platform/locked_region.cpp` | lock quota and errors |
| `GetLogicalProcessorInformationEx` | kernel32 | `platform/processors.cpp` | processors of all groups |
| `SetThreadGroupAffinity`, `GetCurrentThread` | kernel32 | `platform/processors.cpp` | pinning |
