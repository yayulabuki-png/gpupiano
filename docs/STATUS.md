# Development status

## Current verdict

**FAILED / NOT APPROVED FOR LISTENING OR MUSICAL USE**

Project and product name: **bpbp1**. All targets, namespaces, and plugin names use bpbp1.

A modal CoupledPianoCourse engine with slope-based moving-bridge force, Stulov-style hereditary felt, shared Soundboard radiation, Gate A/B/C provisional tests, and offline diagnostic renderers exist. None of this constitutes an approved piano instrument.

## What exists

| Item | Status |
|------|--------|
| Design documents | Present |
| CMake + C++20 physics library (`bpbp1_physics`) | Present |
| `CoupledPianoCourse` (stiff-string modes + moving bridge + felt) | Present (PROVISIONAL) |
| Slope-based bridge force T·(dy/dx) | Present |
| `PianoScale` 88-key table | Present – **PROVISIONAL** |
| Shared `Soundboard` modal bank + radiation proxy | Present (PROVISIONAL scale) |
| `PianoEngine` multi-voice pool | Present |
| Gate A tests (freq, contact, energy range) | Passing locally |
| Offline / chromatic diagnostic WAV | Present (NOT listening-approved) |
| Windows Actions workflow | Present |
| Measured scale / bridge / board admittance | Missing |
| Full energy-work Gate C proof | Missing |
| JUCE VST3 / Standalone (requires libs/JUCE) | Skeleton only |
| Listening binary / Gate F | None |

## Recent numbers (local, A4 / MIDI 69, v≈2 m/s)

- peakF ≈ 35–41 N (still low vs real 100–1000 N range)
- contact ≈ 1.6–1.8 ms (within 10 ms window)
- lossless energy relative range ≈ 0.037
- radiation proxyPeak ≈ 1.8 (after scale raise)
- peakBridge ≈ 1.5e-4 m

## Immediate next work

1. Raise felt stiffness / adjust hereditary parameters toward measured force peaks while preserving contact duration.
2. Tighten energy balance (Gate C) with explicit work accounting at bridge.
3. Introduce position-dependent radiation efficiency from literature curves.
4. Replace provisional mensura with measured data when available.
5. Wire full JUCE path when libs/JUCE is supplied.

## Absolute rule

CI “passed” is runner telemetry. Project verdict stays **FAILED** until Gate F (user listening acceptance).
