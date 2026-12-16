# Architecture — physical piano engine (CoupledPianoCourse baseline)

## Product targets
- Windows x64 standalone application and VST3 instrument.
- JUCE 8.0.10, C++20, MIDI 1.0, 88-key range.
- All build, test, and packaging work runs on GitHub-hosted Windows Actions. Local builds are not acceptance evidence.

## Rebuild principle

Model the causal acoustic chain. Do not assemble unrelated oscillators or arbitrary resonators and rely on gain/EQ to create a piano-like impression. Each subsystem must exchange physically meaningful forces and velocities with adjacent subsystems.

## Target signal and coupling graph

```
MIDI / key velocity
  → action & hammer kinematics
  → nonlinear viscoelastic felt contact (unilateral)
  ↔ transverse stiff-string motion (1/2/3-string course)
  ↔ dynamic bridge mobility (moving termination)
  ↔ spatial orthotropic / ribbed soundboard
  ↔ acoustic radiation field
  → microphone-position pressure / stereo output
```

The double arrows are essential: energy must flow in both directions across the string/bridge/soundboard interfaces. A one-way bridge-force feed is not the target architecture.

## Production architecture: CoupledPianoCourse

- One shared hammer mass and velocity per played key/course.
- 1, 2 or 3 independent string modal banks whose physical parameters come from the scale table (length, tension, linear density, bending stiffness). Unison detuning is applied as documented cents offsets.
- One shared moving-bridge generalized coordinate with inertial cross-coupling terms derived from the reduced Lagrangian.
- Hammer–string contact is unilateral (F ≥ 0). Target felt model is Stulov hereditary exponential-memory kernel; rate-dependent approximations are marked PROVISIONAL.
- Course bridge drive force is transferred to a shared spatial soundboard modal model.
- Soundboard radiation is derived from modal surface velocity and frequency-dependent radiation efficiency; never from raw bridge velocity or tanh of string velocity.

Legacy path (`StiffString` fixed-fixed + interior 0.92L force + provisional single-mode bridge + 12-mode isotropic plate) is permanently retired from the production processor.

## Subsystem requirements

### 1. String
- Governing model: damped stiff-string transverse equation with tension, bending stiffness, and frequency-dependent losses (Bensa et al. form preferred).
- Modal frequencies and inharmonicity are derived from physical parameters; never imposed from MIDI pitch.
- Validate dispersion, decay envelope, boundary conditions, and numerical energy.

### 2. Hammer and felt
- Single hammer mass/velocity per course.
- Unilateral contact; separation produces zero force.
- Felt is nonlinear and history-dependent. Prefer Stulov (1995) state-space form.
- Check momentum transfer and energy dissipation. Calibrate against published force-compression data where available.

### 3. Bridge
- Moving endpoint termination: string bridge-end displacement equals bridge coordinate.
- Frequency-dependent mechanical mobility/admittance (passive).
- Reaction force fed back into the string at every internal substep.
- Discrete energy/work balance must be demonstrable.

### 4. Soundboard
- Orthotropic, ribbed, spatially distributed reduced model or measured modal basis.
- Bridge-location residues and mode shapes required.
- Provisional isotropic rectangular plate is only a temporary regression fixture, never claimed as piano soundboard.

### 5. Acoustic radiation
- Pressure derived from surface velocity field and radiation efficiency / directivity.
- Room effects kept separate.

### 6. Full piano behaviour
- Register-dependent 1/2/3-string courses, documented unison detuning, dampers, sustain / sostenuto / una-corda, sympathetic coupling — only after single-course path is validated.

## Verification gates

1. Single-string / course analytic frequency and inharmonicity agree with the governing equation.
2. Measured numerical spectrum shows stable fundamental and physically plausible partial envelope.
3. Decay rates finite, monotonic where expected, consistent with configured losses.
4. Energy accounting shows no unexplained growth; contact dissipates only the modeled amount.
5. Coupled string/bridge response changes string decay and bridge motion consistently.
6. Soundboard response and radiated pressure checked against reference modal/radiation data.
7. Per-register offline renders + listening review before any listening release.

## Real-time constraints

- No dynamic allocation, locks, or file I/O inside the audio callback.
- All voices (minimum 12) and modal state buffers pre-allocated in `prepareToPlay()`.
- Worst-case polyphony and CPU measured on Windows CI.
