# Decisions

## Pins (checked 2026-12-30)

| Item | Pin |
|---|---|
| MSVC toolset | 14.52 (cl 19.52), enforced by `CMakeLists.txt` |
| Windows SDK | 10.0.26100.0 |
| CMake | 4.5.0 |
| vcpkg baseline | `5b8ceba742fd2e081353562aa736febf128e939e` |
| Catch2 | 3.16.1 |
| CI runner | `windows-2025-vs2026` |
| clang-format | 20.1.8 |

## Approvals (2026-12-30)

- Catch2 v3 through vcpkg.
- `--run`, `--loops`, `--log` for the CI run step.
- 512 MiB of free memory held back when the size is empty.
- Admin rights may be requested for operations that need them. None does so far.

## Language mode

`/std:c++23` is added with `add_compile_options`; `CMAKE_CXX_STANDARD` stays unset so CMake
cannot substitute `/std:c++latest` or `/std:c++23preview`.

## Stage 1: locked memory and DRAM access (CI run 52710201137)

| Measurement on `windows-2025-vs2026` | Result |
|---|---|
| Locked | 256 MiB of 256 MiB |
| Logical processors | 4, one group |
| Streaming write | 24.6 GiB/s |
| Read | 35.5 GiB/s |

- Failure path: an impossible size fails at `reserve` with an error code; a stop request fails at
  `cancelled`. A shortfall keeps the locked part; below 64 MiB it fails at `lock`.
- Unverified: locking without elevation (the runner is elevated), the largest lockable size,
  more than one processor group, throughput on physical hardware.
