# Development status

## Current verdict

**FAILED / NOT APPROVED FOR LISTENING OR MUSICAL USE**

The repository has just been seeded with documentation. No production code, no Windows binary, and no listening candidate exists yet.

## Absolute failure classification

Until the final Windows Standalone/VST3 product passes independent physical-model validation **and** explicit user listening acceptance, every build, implementation attempt, test case, prototype, and intermediate engineering result is classified as **FAILED**. GitHub Actions “passed” or “success” is runner telemetry only and must never be used as the project verdict.

## Immediate next work

1. CMake + JUCE 8.0.10 project skeleton.
2. `CoupledPianoCourse` class skeleton (header + implementation) with documented physical parameters and energy diagnostic hooks.
3. Gate A regression suite:
   - Scale-table → modal frequency / inharmonicity
   - Frequency-dependent loss (Bensa-style)
   - Temporal convergence (1× / 2× / 4× substeps)
   - Lossless energy drift bound
4. Only after Gate A is green on Windows CI may Gate B (hammer/felt) begin.

## Known defects (initial empty state)

- No source code yet.
- No scale table implementation.
- No moving-bridge termination.
- No hereditary felt state.
- No measured bridge admittance or soundboard modes.
- No `processBlock()` path.
- No offline render diagnostics.

## Research basis (non-exhaustive)

See [RESEARCH.md](RESEARCH.md) for the full register. Primary guiding references:

- Chaigne & Askenfelt (1994) – struck stiff string
- Bensa et al. (2003) – dispersion, losses, digital waveguides
- Stulov (1995) – hereditary hammer felt
- Chabassier, Chaigne & Joly (2014/2016) – full coupled piano, energy methods
- Ege & Chaigne (2012) – bridge-end conditions / admittance
- Boutillon & Ege (2013), Suzuki (1986), Miranda Valiente et al. (2024) – soundboard mobility and radiation

These references guide design; they do not prove the current (empty) implementation matches a piano.
