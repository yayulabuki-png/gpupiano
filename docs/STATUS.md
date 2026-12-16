# Development status

## Current verdict

**FAILED / NOT APPROVED FOR LISTENING OR MUSICAL USE**

Project and product name: **bpbp1**.

## Design premise

- **256-voice polyphony** (`PianoEngine::kMaxVoices = 256`). Standalone/VST3 prepare with 256 voices.
- Real-time path: pre-allocated voice pool, no heap allocation in `renderNextSample` / `processBlock`.

## What exists

| Item | Status |
|------|--------|
| CMake + C++20 physics (`bpbp1_physics`) | Present |
| `CoupledPianoCourse` + slope bridge + Stulov felt | Present (PROVISIONAL) |
| `PianoScale` 88-key ET-aligned provisional | Present |
| Shared `Soundboard` + radiation proxy | Present (PROVISIONAL) |
| `PianoEngine` **256-voice** pool | Present |
| Gate A tests | Passing |
| Windows CI: physics + VST3 + Standalone | Configured |
| Gate F listening approval | None |

## Recent numbers (local, A4)

- f1 ≈ 439.8 Hz
- peakF ≈ 53–64 N (still low vs measured)
- contact ≈ 1.3 ms

## Absolute rule

CI “passed” is runner telemetry. Project verdict stays **FAILED** until Gate F.
