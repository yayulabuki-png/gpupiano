# Development status

## Current verdict

**FAILED / NOT APPROVED FOR LISTENING OR MUSICAL USE**

Project and product name: **bpbp1**.

## Design premises

| Premise | Spec |
|---------|------|
| Polyphony | **256 voices** (pre-allocated pool) |
| Sample rate | **44.1 kHz – 384 kHz** (host-selectable) |
| Bit depth | **16 / 24 / 32 bit** (host/device preference; internal float32/float64) |
| Real-time | No heap allocation in `renderNextSample` / `processBlock` |

## What exists

| Item | Status |
|------|--------|
| CMake + C++20 physics | Present |
| CoupledPianoCourse + Stulov felt + moving bridge | PROVISIONAL |
| PianoScale ET-aligned provisional | Present |
| Soundboard radiation proxy | PROVISIONAL |
| PianoEngine 256-voice + SR/bit-depth config | Present |
| VST3 / Standalone (JUCE) double-precision capable | Present |
| Gate A | Passing |
| Gate F listening approval | None |

## Absolute rule

CI “passed” is runner telemetry. Project verdict stays **FAILED** until Gate F.
