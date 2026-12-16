# Development status

## Current verdict

**FAILED / NOT APPROVED FOR LISTENING OR MUSICAL USE**

Project and product name: **bpbp1**.

## What exists

| Item | Status |
|------|--------|
| CMake + C++20 physics (`bpbp1_physics`) | Present |
| `CoupledPianoCourse` + slope bridge + Stulov felt | Present (PROVISIONAL) |
| `PianoScale` 88-key table | Present – **PROVISIONAL** (A4 f1 ≈ 441 Hz) |
| Shared `Soundboard` + radiation proxy | Present (PROVISIONAL) |
| `PianoEngine` multi-voice | Present |
| Gate A tests | Passing |
| Windows CI: physics + VST3 + Standalone | Green (JUCE FetchContent 8.0.10) |
| Offline diagnostics | Present (NOT listening-approved) |
| Measured scale / board admittance | Missing |
| Full Gate C energy–work proof | Partial |
| Gate F listening approval | None |

## Recent numbers (local, A4 / MIDI 69, v≈2–2.5 m/s)

- f1 ≈ **440.8 Hz**
- peakF ≈ 44–50 N (still below typical measured 100–1000 N)
- contact ≈ 1.3 ms
- lossless energy relative range ≈ 0.058
- radiation proxyPeak ≈ 4–9 (diagnostic only)
- peakBridge ≈ 0.2 mm

## Immediate next work

1. Felt calibration toward higher measured peak force at realistic contact duration.
2. Gate C energy–work tightening.
3. Radiation efficiency vs frequency from literature.
4. Extend mensura consistency across registers (bass/treble ET alignment).
5. Standalone smoke listening path (not Gate F).

## Absolute rule

CI “passed” is runner telemetry. Project verdict stays **FAILED** until Gate F.
