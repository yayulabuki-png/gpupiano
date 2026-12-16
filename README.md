# GPUPiano / Gameand

**Sample-free physical modeling piano engine**  
Windows x64 Standalone + VST3  
JUCE 8.0.10 · C++20 · GitHub Actions (Windows/MSVC only)

> **Current project verdict: FAILED / NOT APPROVED FOR LISTENING OR MUSICAL USE**  
> Until the final product passes independent physical validation **and** explicit user listening acceptance, every build, test, intermediate result, and artifact is classified as **FAILED**.  
> CI “passed” / “success” is runner telemetry only and must never be recorded as project success.

## Absolute constraints

- No recorded piano audio, samples, SF2/SF3, wavetables, or prerecorded impulse responses as tone sources.
- No FM synthesis, artificial harmonic injection, or EQ/reverb/gain used to mask physical-model defects.
- Sound is generated exclusively from computed physical states of string, hammer/felt, bridge, soundboard, and radiation.
- Physical parameters (length, tension, linear density, EI) are taken from scale tables; MIDI pitch is never used to back-solve µ or T.
- Bridge termination must be a moving endpoint coupled to passive admittance — never fixed ends + interior 0.92L force pickup.
- One shared hammer per 1/2/3-string course; Stulov-style hereditary felt model is the target (rate-dependent approximation is provisional only).
- Audio-thread safety: no allocation, locks, or file I/O inside `processBlock()`.

## Architecture baseline

Production path is built exclusively around **`CoupledPianoCourse`**:

- One hammer state shared by the course
- 1–3 independent stiff-string modal banks (with documented unison detuning)
- One shared moving-bridge coordinate with inertial coupling
- Force transfer to a shared spatial soundboard modal model
- Radiation derived from surface velocity and frequency-dependent efficiency

Legacy `StiffString` + `PassiveStringBridge` + 12-mode isotropic plate path is retired and retained only as historical diagnostic baseline.

## Verification gates (must be passed in order)

| Gate | Focus |
|------|--------|
| **A** | Single / course string – frequency, inharmonicity, dispersion, frequency-dependent loss, temporal convergence |
| **B** | Hammer–felt contact – unilateral force, hereditary hysteresis, momentum/energy exchange, velocity dependence |
| **C** | String–bridge coupling – passive admittance, discrete energy balance, work cancellation |
| **D** | Soundboard + radiation – spatial modes, bridge-point residues, frequency-dependent radiation efficiency |
| **E** | Full JUCE `processBlock()` path – A0/C4/A4/C8, 12-note polyphony, peak/RMS, spectral/decay diagnostics, real-time headroom |
| **F** | User listening acceptance |

Only after Gate F may any build be marked successful.

## Documentation map

| Document | Purpose |
|----------|---------|
| [docs/DEVELOPMENT_LOG.md](docs/DEVELOPMENT_LOG.md) | Chronological engineering ledger, every build, every failure |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | Current signal/energy flow and subsystem requirements |
| [docs/RESEARCH.md](docs/RESEARCH.md) | Full bibliographic research register and design implications |
| [docs/STATUS.md](docs/STATUS.md) | Live verdict, known defects, next required work |
| [docs/RECORDING_AND_BUILD_POLICY.md](docs/RECORDING_AND_BUILD_POLICY.md) | Mandatory recording, numbering, and announcement rules |
| [docs/PRODUCTION_COURSE_INTEGRATION_AUDIT.md](docs/PRODUCTION_COURSE_INTEGRATION_AUDIT.md) | Latest course-integration source audit |

## Build & CI policy

- Windows x64 / MSVC only. Linux builds are not acceptance evidence.
- Every Actions run receives an immutable candidate build number (`build-<run_number>` or `candidate-build-<run_number>`).
- Artifacts may be published for diagnostic download but must carry the explicit label **NOT APPROVED FOR LISTENING OR MUSICAL USE**.
- Documentation-only commits do not create binary builds.

## Next required engineering work

1. Seed complete documentation (this commit).
2. Establish CMake + JUCE 8.0.10 skeleton with `CoupledPianoCourse` as the sole production voice model.
3. Implement Gate A regressions (physical scale → modal frequencies / inharmonicity / loss / convergence).
4. Proceed sequentially through Gates B–E; never skip energy or spectral validation.
5. No listening release until Gate F.

---

*This repository records every failure. Intermediate “green” CI results do not rewrite history.*
