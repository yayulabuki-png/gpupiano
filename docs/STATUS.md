# Development status

## Current verdict

**FAILED / NOT APPROVED FOR LISTENING OR MUSICAL USE**

Project and product name: **bpbp1**.

## What exists

| Item | Status |
|------|--------|
| CMake + C++20 physics (`bpbp1_physics`) | Present |
| `CoupledPianoCourse` + slope bridge + Stulov felt | Present (PROVISIONAL) |
| `PianoScale` 88-key table | Present – **PROVISIONAL** |
| Shared `Soundboard` + radiation proxy | Present (PROVISIONAL) |
| `PianoEngine` multi-voice | Present |
| Gate A tests | Passing |
| Windows CI: physics + VST3 + Standalone (JUCE FetchContent 8.0.10) | Green |
| Offline / chromatic diagnostics | Present (NOT listening-approved) |
| Measured scale / board admittance | Missing |
| Full energy-work Gate C proof | Partial (bridge work accumulator) |
| Gate F listening approval | None |

## Recent numbers (local, A4 / MIDI 69, v≈2–2.5 m/s)

- f1 ≈ 403 Hz (closer to 440; still provisional mensura)
- peakF ≈ 41–47 N (still below typical measured 100–1000 N)
- contact ≈ 1.4–1.6 ms
- lossless energy relative range ≈ 0.065
- radiation proxyPeak ≈ 7 (diagnostic scale only)
- peakBridge ≈ 0.2 mm

## Immediate next work

1. Further felt / contact calibration toward measured force peaks without stretching contact duration.
2. Tighten Gate C energy–work balance.
3. Refine radiation efficiency vs frequency from literature.
4. Continue mensura toward ET fundamentals with physical tension/density bounds.
5. Optional: minimal editor UI for Standalone test listening (still not Gate F).

## Absolute rule

CI “passed” is runner telemetry. Project verdict stays **FAILED** until Gate F.
