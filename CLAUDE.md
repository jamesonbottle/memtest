# CLAUDE.md

memtest - user-mode memory tester. C++23, Win32 UI, Windows x64 only.

## Scope
- Features - requested scope only
- New dependency, scope change, security model change - ask first

### Project
- In scope - features below, staged plan below
- Out of scope - x86, ARM64, ARM64EC, other OSes, drivers, AWE, large pages, ECC/WHEA reading, temperature or SPD reading, installer
- Minimum OS - Windows 10 1803 x64

## Dependencies
- Priority - standard library / platform API → maintained package → custom code
- Before custom code - record rejected options in `docs/decisions.md`
- Package acceptance - stable release, updated within 12 months, permissive license, wide adoption
- Privileged component - first-party packages only; exception → user approval
- Versions - exact pins, lockfile committed, no preview or experimental
- New version - verify on official registry, prove by build; blocked → fallback, record reason

### Project
- Runtime - C++23 standard library and Win32 only
- Tests - Catch2 v3 (BSL-1.0; 3.16.1 seen 2026-10), vcpkg manifest with `builtin-baseline`; approved 2026-12-30
- Toolchain - MSVC Build Tools 14.52, Visual Studio 2026 18.12 (or LTSC 18.11), CMake
- Exact CMake, Windows SDK, vcpkg baseline, Catch2 pins - set in Stage 0
- Custom PRNG and hash - `<random>` engines lack O(1) indexed access; distributions and `std::hash` are not stable across implementations
- Privileged components - none

## Build
- Warnings - errors
- Suppression - only with recorded reason
- Dynamic eval, runtime codegen, untyped escapes - ask first
- Behavior unconfirmed by docs - mark **verify**; prove by build
- Release artifacts - run and check; debug build is no proof

### Project
- Flags - `/std:c++23 /W4 /WX /permissive- /utf-8 /sdl /guard:cf /MT`; linker `/WX`
- **verify** - CMake emits `/std:c++23` and no `/std:c++latest` or `/std:c++23preview`
- x64 guard - `#error` unless `_M_X64` and not `_M_ARM64EC`
- Instruction set - SSE2 baseline; `clflushopt` when CPUID reports it, else `clflush`
- Test accesses - intrinsics or `volatile` only, so the optimizer cannot remove or forward them
- Output - one `memtest.exe`, manifest `asInvoker`, Per-Monitor V2 DPI, common controls v6

## Structure
- Entry layer, I/O, pure logic, contracts - separate
- Core - pure logic; no I/O, no platform calls, no outward dependencies
- Entry layer - wiring only
- External calls (OS, native, remote) - listed in one place

### Project
```
src/main.cpp    parse arguments, wire, start UI
src/contracts/  Config, Status, ErrorRecord, MemoryOps concept, Clock, ErrorSink
src/core/       seeds, orders, patterns, march tables, coverage, tests, registry
src/kernels/    x64 MemoryOps: load, store, stream, flush, fence, copy
src/engine/     threads, barriers, passes, cancellation, status snapshot
src/platform/   all non-UI Win32 calls
src/ui/         window, controls, formatting
tests/          unit tests, fault-injecting MemoryOps
docs/           decisions.md, external-calls.md
```
- Core tests are templates over `MemoryOps`: real kernels in the program, faulty memory in unit tests
- `docs/external-calls.md` - single list of every OS call and intrinsic

## Code
- I/O - non-blocking, cancellable; never on UI or request-critical thread
- Resources - scoped ownership for every handle, connection, lock
- Concurrency - no shared mutable state without owner
- Results - same input → same output
- Abstractions - at defined extension points only

### Project
- Workers - `std::jthread`, `std::barrier`, `std::stop_token`
- Ownership - a thread writes only its own slice; coverage counters are written only at the barrier
- Stop - checked at least every 1 MiB; waits are cancellable
- UI thread - never tests, allocates, locks memory or writes the log

## Values and extension
- New feature - new unit or data entry + one registration line
- Each value - single source
- Magic numbers and strings - none in logic or views; exempt: `0`, `1`, platform constants
- Limits, timeouts, delays - typed config with defaults
- Paths - platform APIs; never literal user or drive paths
- Registration - explicit; no auto-scanning
- Invalid or missing config - default, log once
- Plugin loading - none unless in scope

### Project
One `Config` struct. Overrides come from the command line and UI only. Pattern bytes, march tables and hash constants are named `constexpr` data.

| Value | Default |
|---|---|
| Free memory held back when size is empty | 512 MiB |
| Minimum test size | 64 MiB |
| Window size | 1024 MiB |
| Status refresh / memory refresh | 500 ms / 1 s |
| Stop latency limit | 200 ms |
| Errors kept in detail | 1000 |
| Short-idle wait ranges | 2-4 ms, 45-75 ms |
| Short-idle chunk | 4 MiB |
| Storm passes / evolving passes / disturb passes | 4 / 16 / 4 |
| Page shuffle time | 60 s |
| Hammer rounds / reads per round | 16 / 1,000,000 |

## Security
- Least privilege - elevated code as small as possible
- Trust boundary - authenticate peer, validate all input
- Privileged config and data - never in user-writable paths
- Sensitive data - never logged at default level
- Secrets - never in repository
- Known risks - record, never hide

### Project
- Elevation - allowed for operations that need admin rights; request only when needed; record each reason in `docs/decisions.md`; manifest stays `asInvoker`
- Input - command line and edit fields are range-checked
- Log - under `%LOCALAPPDATA%\memtest\` via `SHGetKnownFolderPath`; `--log` overrides

## Interface
- Platform conventions and components - first
- Waiting states - one progress pattern; no layout shift
- Input - never delayed by output or animation

### Project
One fixed-layout window, standard controls.

```
Memory        Total: <n> MB            Free: <n> MB
Test settings Megabytes [ all free ]   CPU threads [ 16 ]   [Start / Stop]
Test status   State: <state>, loop <n>, <test>
              Duration: hh:mm:ss
              Coverage: min <n> per page, <n> % of pages verified
              Errors: <n>              Seed: 0x<16 hex>
              [ progress bar ]
```

- MB - 1,048,576 bytes
- Total / Free - `GlobalMemoryStatusEx`: `ullTotalPhys` / `ullAvailPhys`
- Megabytes empty - filled at Start with free MB minus the held-back amount
- CPU threads - default and maximum: logical processors in all groups
- State - Idle, Allocating, Running, Stopping, Passed, Failed, Cannot run
- Settings - disabled while running
- Close during a run - request stop, close when workers finish

### Command line
| Flag | Meaning |
|---|---|
| `-mb N` | test size |
| `-t N` | thread count |
| `--seed N` | run seed, decimal or `0x` hex; random if absent |
| `--start-loop N` | first loop, default 1 |
| `--hammer` | add the hammer test |
| `--run` | start at once (for CI) |
| `--loops N` | exit after N loops: 0 pass, 1 errors, 2 cannot run (for CI) |
| `--log PATH` | log file (for CI) |

## Features

### Terms
- Word 8 B; beat 4 B; line 64 B; page 4 KiB
- Region - all locked test memory, one contiguous block; `off` = byte offset in it
- Window - contiguous part of the region
- Slice - one thread's page-aligned share of the region or window
- Pass - one walk over every line of a slice; all threads meet at a barrier after it
- Fill - write, flush, fence. Verify - read from flushed lines and compare
- `R` test spans the region; `W` test spans one window per loop

### Memory allocation
- `VirtualAlloc`, then `SetProcessWorkingSetSizeEx`, then `VirtualLock` in chunks (**verify** in Stage 1)
- Lock shortfall - test only locked memory; show requested and tested MB
- Threads - pinned one per logical processor with `SetThreadGroupAffinity`
- While running - `SetThreadExecutionState` blocks system sleep

### Seeds, orders, windows, replay
```
mix64(z)        SplitMix64 finalizer
derive(k, n)    mix64(k + (n + 1) * 0x9E3779B97F4A7C15)
loop_seed     = derive(run_seed, loop)                      loops start at 1
test_seed     = derive(loop_seed, fnv1a64(test_id))
data_key      = derive(derive(test_seed, DATA), pass)
H(off)        = derive(data_key, off / 8)                   no thread input
order_key     = derive(derive(derive(test_seed, ORDER), thread), pass)
choice(n)     = derive(derive(test_seed, CHOICE), n)
first_window  = derive(run_seed, fnv1a64(test_id)) mod W    W = window count
window(loop)  = (first_window + loop - 1) mod W
```
- W = max(1, region / window size); equal page-aligned windows, last takes the remainder
- Replay - same `--seed`, `-mb`, `-t` give the same data, orders, windows and choices
- Log header - seed, tested MB, threads, start loop, build version, CPU flush instruction
- Test IDs are stable strings; renaming one changes its data

Varies with the seed: H and address data, random orders, pointer chains, disturb traffic, page-shuffle operations, PRBS phase, `turn-var` switch lengths, adjacency burst lengths, cross-core partner, bulk block size and order, short-idle waits, hammer count, spacing and data.

Fixed: test order; march read/write sequences; solid, checkerboard, stressapptest, walking-bit, victim-lane and non-PRBS lane patterns; 2 s and 8 s idle waits; descending order is the exact reverse of ascending.

### Line orders
N = lines in the slice, b = bits needed for N - 1, position k.

| Order | Line visited |
|---|---|
| sequential | k |
| reverse | N - 1 - k |
| bit-reversed | b-bit reversal of k; values ≥ N skipped |
| Gray | k xor (k >> 1); values ≥ N skipped |
| butterfly | 0, N-1, 1, N-2, ... |
| random | keyed bijection on b bits (xor, odd multiply, xor-shift; 3 rounds), repeated while ≥ N |
| stride s | 0, s, 2s, ...; then 1, 1+s, ...; up to s - 1 |

### Errors and coverage
- Error count - failed 64-bit comparisons
- Error record - loop, test, pass, thread, `off`, expected, actual, xor
- Coverage - one saturating byte per page (about 8 MiB for 32 GiB), shown as the minimum over all pages; `255+` at the limit
- A page gains 1 when a completed pass has compared all its words; a march element with several reads counts once
- Not counted - `cached` test, stopped passes, random spot checks
- Also shown - percent of pages verified at least once

### Tests
Run in this order each loop. One registry line each. `~` = inverted.

| ID | Span | Definition |
|---|---|---|
| `addr` | R | March X, 0 = `off xor data_key`, 1 = `~0`; sequential, reverse, bit-reversed, Gray, butterfly, random |
| `stride` | W | For strides 64 B to 2 MiB (powers of 2): fill H in stride order, verify twice in two random orders |
| `solid` | R | Bytes 00 FF AA 55 CC 33 F0 0F: fill, verify, fill `~`, verify |
| `sat` | W | stressapptest sets (below) at 32, 64, 128, 256-bit repeat, normal and `~` |
| `walk` | R | Beat i = `1 << (i mod 32)`, then `~` |
| `lanes` | W | Eight lane styles (below), normal and `~` |
| `victim` | W | 32 victim lanes x 6 modes (below) |
| `march` | W | Eleven classic marches (below), sequential order |
| `cminus` | W | March C-: sequential, reverse, random, bit-reversed, Gray, butterfly, strides 128 B, 4 KiB, 64 KiB, 2 MiB |
| `turn` | W | March X on H; read k lines then stream-write them; k = 1, 2, 4, 8, 16, 32, 64 |
| `turn-var` | W | As `turn`, each k = 1-64 from `choice` |
| `adjacent` | W | Stream-write b lines, `mfence`, read and compare the same lines; b = 1-16 from `choice`; H then `~H` |
| `sse2-nt` | W | March X on H with 16 B loads and streaming stores |
| `cached` | W | March X on H without flush; reads may come from cache |
| `soak` | W | Six data keys: fill H in random order, verify in two other random orders |
| `cross` | R | Fill own slice; verify slice of thread `(t + s) mod T` in reverse; s = 1 + `choice` mod (T - 1); s = 0 if T = 1 |
| `chase` | W | Line word 0 = address of next line, words 1-7 = H; random cycle split into 1, 2, 4, 8, 16, 32 chains |
| `bulk` | R | Slice halves: fill source with H, copy by `memcpy`, `rep movsb`, streaming; block 4 KiB-2 MiB (power of 2) and block order seeded; verify both |
| `storm` | W | Verify lines sequentially; after each, check and rewrite one random line with H |
| `storm-lanes` | W | As `storm` with SSO, crosstalk, 0011 data |
| `storm-nt` | W | As `storm` with SSE2 reads and streaming rewrites |
| `storm-rand` | W | As `storm` with random read order, independent of the rewrite order |
| `evolve` | W | Line j period p = 1 + `derive(data_key, j)` mod 8; pass n verifies generation (n-1)/p, then writes generation n/p if p divides n |
| `checker` | R | 0x55 inverted in every odd block of 64 B, 4 KiB, 8 KiB, 64 KiB, 2 MiB: fill, verify, fill `~`, verify |
| `idle-long` | R | Fill H, wait 2 s, verify; fill `~H`, wait 8 s, verify |
| `idle-short` | W | Per chunk, all threads together: fill H, wait, verify; one sweep per wait range |
| `disturb` | W | A = window, B = next window (halves if W = 1): fill both; check and rewrite B in random order with new data each pass; verify A, then B |
| `shuffle` | R | Own-slice 4 KiB pages: random copy, refill, invert, check for 60 s; final verify |
| `hammer` | W | Opt-in with a warning dialog. Read and `clflush` 2 or 9 aggressors repeatedly, `mfence`; verify window; aggressor spacing 8 KiB-2 MiB (power of 2) |

Rules:
- March data: 0 = all zeros, 1 = all ones unless the row says otherwise; with H, 0 = H and 1 = `~H`
- March element: apply all operations to a line, flush it, move on; fence after the element; `⇕` runs ascending
- `cached` omits every flush
- `chase`: compare the loaded pointer before following it; on mismatch report and continue from the expected line
- `storm*`, `evolve`, `disturb`, `shuffle`: check old content before overwriting it
- `shuffle`: 4 B of state per page (data generation, inverted flag); copy carries the state with the data
- `shuffle`: the seed fixes the operation sequence

#### Classic marches
```
MATS+   ⇕(w0); ⇑(r0,w1); ⇓(r1,w0)
MATS++  ⇕(w0); ⇑(r0,w1); ⇓(r1,w0,r0)
X       ⇕(w0); ⇑(r0,w1); ⇓(r1,w0); ⇕(r0)
Y       ⇕(w0); ⇑(r0,w1,r1); ⇓(r1,w0,r0); ⇕(r0)
C-      ⇕(w0); ⇑(r0,w1); ⇑(r1,w0); ⇓(r0,w1); ⇓(r1,w0); ⇕(r0)
A       ⇕(w0); ⇑(r0,w1,w0,w1); ⇑(r1,w0,w1); ⇓(r1,w0,w1,w0); ⇓(r0,w1,w0)
B       ⇕(w0); ⇑(r0,w1,r1,w0,r0,w1); ⇑(r1,w0,w1); ⇓(r1,w0,w1,w0); ⇓(r0,w1,w0)
U       ⇕(w0); ⇑(r0,w1,r1,w0); ⇑(r0,w1); ⇓(r1,w0,r0,w1); ⇓(r1,w0)
LR      ⇕(w0); ⇓(r0,w1); ⇑(r1,w0,r0,w1); ⇑(r1,w0); ⇑(r0,w1,r1,w0); ⇑(r0)
SS      ⇕(w0); ⇑(r0,r0,w0,r0,w1); ⇑(r1,r1,w1,r1,w0); ⇓(r0,r0,w0,r0,w1); ⇓(r1,r1,w1,r1,w0); ⇕(r0)
PMOVI   ⇓(w0); ⇑(r0,w1,r1); ⇑(r1,w0,r0); ⇓(r0,w1,r1); ⇓(r1,w0,r0)
```

#### stressapptest sets
- walkingOnes, walkingInvOnes, walkingZeros, OneZero, JustZero, JustOne, JustFive, JustA, FiveA, FiveA8, Long8b10b, Short8b10b, Checker8b10b, Five7, Zero2fd
- Source - `stressapptest/src/pattern.cc`, Apache-2.0; keep attribution in `THIRD_PARTY_NOTICES`
- Source weights are not used

#### Lane styles
Beat i, lane L = bit L.

| Style | Value |
|---|---|
| SSO | all lanes = i mod 2 |
| crosstalk | `0x55555555` on even i, `0xAAAAAAAA` on odd i |
| 0011 | all 0 if i mod 4 < 2, else all 1 |
| 00001111 | all 0 if i mod 8 < 4, else all 1 |
| 8/8 | all 0 if i mod 16 < 8, else all 1 |
| pulse | all 1 if i mod 8 = 0, else all 0 |
| skew | bit L = 1 if (i - L) mod 8 < 4 |
| PRBS7 | x^7 + x^6 + 1; bit L = `s[(i + 4L + phase) mod 127]`; phase from `choice` |

#### Victim modes
a = i mod 2. Victim lane v, other 31 lanes are aggressors.

| Mode | Victim | Aggressors |
|---|---|---|
| hold-0 | 0 | a |
| hold-1 | 1 | a |
| anti-phase | not a | a |
| quiet-0 | a | 0 |
| quiet-1 | a | 1 |
| half-rate | (i / 2) mod 2 | a |

## Workflow
- Stages - in order; gate passes before next
- Riskiest integration - spike first
- Core - test first
- Each invariant - tested
- Progress tick - only after verification

### Invariants
1. Same seed, size, threads and loop give the same choices
2. `--start-loop N` matches loop N of a run from loop 1
3. Every order visits each line once; descending is its exact reverse
4. W consecutive loops visit every window once
5. Coverage rises only for completed, uncached verify passes and saturates at 255
6. An unverified pointer is never dereferenced
7. Rewrites in `storm*`, `evolve`, `disturb`, `shuffle` cannot hide an earlier error
8. Stop takes effect within the latency limit
9. Injected stuck bits, flipped bits and address aliases are detected and located
10. Release build keeps every test load and store

## Staged plan

### Stage 0 - scaffold
- [ ] `.gitignore`, CMake presets (x64), vcpkg manifest, layout, empty window, CI
- Gate: CI green; exe is x64; build log shows `/std:c++23`; all pins recorded

### Stage 1 - spike: locked memory and real DRAM access
- [ ] Lock free memory without elevation
- [ ] Flush, fence, streaming kernels; disassembly check
- [ ] Threads across processor groups; throughput measured
- Gate: lockable size, failure path and throughput recorded in `docs/decisions.md`; spike-only code not committed

### Stage 2 - core
- [ ] Seeds, orders, windows, slices, coverage; faulty `MemoryOps`
- Gate: golden vectors and invariants 1, 3, 4, 5 pass

### Stage 3 - engine and first tests
- [ ] Barriers, cancellation, error sink, log, command line, `addr`, `solid`
- Gate: injected faults reported at the right `off`; exit codes correct; invariants 2, 8, 10 pass

### Stage 4 - UI
- [ ] Window, live memory values, settings, status
- Gate: every field matches the Interface section; UI responds during allocation and test; checked at 100, 150, 200 % DPI

### Stage 5 - patterns and marches
- [ ] `sat`, `walk`, `lanes`, `victim`, `march`, `cminus`, `checker`
- Gate: generated data and operation sequences match the definitions; faults detected

### Stage 6 - order, bus and transfer tests
- [ ] `stride`, `turn`, `turn-var`, `adjacent`, `sse2-nt`, `cached`, `soak`, `cross`, `chase`, `bulk`
- Gate: invariant 6 passes; `cached` adds no coverage

### Stage 7 - stress and timing
- [ ] `storm`, `storm-lanes`, `storm-nt`, `storm-rand`, `evolve`, `idle-long`, `idle-short`, `disturb`, `shuffle`
- Gate: invariant 7 passes; short waits measured with a high-resolution waitable timer

### Stage 8 - hammer and release
- [ ] `hammer` behind `--hammer`
- [ ] Full loop on real hardware with the release exe; replay of one seed
- Gate: invariant 9 passes across the suite; unverified items listed

## CI
- Triggers - push to `main`, pull request, manual
- Steps - lint → test → release build → run built artifact → check output
- Permissions - read-only; fixed timeout
- Actions and images - pinned to commit SHA or digest
- Tests needing elevation or external services - skip when unavailable

### Project
- Runner - Windows x64 with MSVC 14.52 (**verify** image label and toolset)
- Lint - `clang-format --dry-run --Werror`, MSVC `/analyze`
- Run - `memtest.exe --run --loops 1 -mb 256 -t 2 --seed 1 --log ci.log`
- Check - exit code 0, zero errors in `ci.log`
- **verify** - hosted runner can create the window and lock 256 MiB

## Git
- Commit as work progresses; never one bulk commit
- Each commit - serious, real implementation or reimplementation
- Patches, fixes, hacks, workarounds - never committed
- Defect before commit - solve before commit
- Defect in committed code - reimplement affected part, as `refactor`
- Format - `type(scope): imperative summary`, max 72 chars; body: why
- Types - `feat`, `perf`, `refactor`, `test`, `build`, `ci`
- Each commit - zero warnings, tests pass
- Tests - same commit as covered code
- Docs, config changes - inside the related implementation commit
- No unrelated changes; no mixed formatting and logic
- Never commit - generated files, binaries, secrets; `.gitignore` first
- Staging - named files; review `git diff --staged`
- Author - configured git author; git config unchanged
- Branch - commit on `main`, always push without asking; no new branches
- Force push, history rewrite, tag - ask first

## Reporting
- API signatures - verify against current docs; no guessing
- Unverified items, missed targets - report plainly

### Approved 2026-12-30
- Catch2 and vcpkg (new dependency)
- `--run`, `--loops`, `--log` (additions for the CI run step)
- 512 MiB held back instead of literally all free memory
- Elevation where an operation needs it

### Open verify items
- Working-set increase and `VirtualLock` limit without elevation
- CMake C++23 flag mapping
- CI runner toolset, window creation, memory locking
- Stop latency on random-order passes
- MATS++, X, Y, A notations against a published source
