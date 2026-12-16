# Development status

## Current verdict

**FAILED / NOT APPROVED FOR LISTENING OR MUSICAL USE**

Project and product name: **bpbp1**.

## What exists

| Item | Status |
|------|--------|
| CMake + C++20 physics (`bpbp1_physics`) | Present |
| `CoupledPianoCourse` + slope bridge + Stulov felt | Present (PROVISIONAL) |
| `PianoScale` 88-key | Present – **PROVISIONAL ET-aligned** |
| Shared `Soundboard` + radiation proxy | Present (PROVISIONAL) |
| `PianoEngine` multi-voice | Present |
| Gate A tests | Passing |
| Windows CI: physics + VST3 + Standalone | Configured |
| Offline diagnostics | Present (NOT listening-approved) |
| Measured scale / board admittance | Missing |
| Full Gate C energy–work proof | Partial |
| Gate F listening approval | None |

## Recent numbers (local)

- A4 f1 ≈ **439.8 Hz** (~ −0.7 cent)
- A0…C8 ideal-scale f1 within ~2 cents of ET (modal, with stiffness)
- peakF ≈ 43–49 N at v≈2–2.5 m/s (still low vs measured)
- contact ≈ 1.3 ms
- lossless energy relative range ≈ 0.056

## Immediate next work

1. Felt / contact force toward measured peaks.
2. Gate C energy–work.
3. Radiation efficiency curves.
4. Measured mensura when available.

## Absolute rule

CI “passed” is runner telemetry. Project verdict stays **FAILED** until Gate F.
