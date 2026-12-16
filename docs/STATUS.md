# Development status

## Current verdict

**FAILED / NOT APPROVED FOR LISTENING OR MUSICAL USE**

Repository has been seeded with documentation and a minimal C++ physics scaffolding (`CoupledPianoCourse`, `PianoScale` placeholder, Gate A test outline). No complete physical model, no JUCE processor, no Windows binary, and no listening candidate exists.

## Absolute failure classification

Until the final Windows Standalone/VST3 product passes independent physical-model validation **and** explicit user listening acceptance, every build, implementation attempt, test case, prototype, and intermediate engineering result is classified as **FAILED**. GitHub Actions “passed” or “success” is runner telemetry only.

## What exists now

| Item | Status |
|------|--------|
| Design documents | Present |
| CMake + C++20 physics library skeleton | Present |
| `CoupledPianoCourse` public interface + stubs | Present |
| `PianoScale` placeholder (zero physical data) | Present |
| Gate A test scaffolding | Present |
| Real scale table data | Missing |
| Moving-bridge termination | Missing |
| Hereditary felt (Stulov) | Missing |
| Soundboard / radiation | Missing |
| JUCE 8.0.10 integration | Missing (user must supply `libs/JUCE`) |
| Windows Actions workflow | Missing |
| Any listening binary | None |

## Immediate next work

1. Populate `PianoScale` with a documented physical mensura (Estonia-Minion or measured equivalent).
2. Complete Gate A regressions (frequency, inharmonicity, loss, temporal convergence, lossless energy bound) and obtain a Windows CI result.
3. Only after Gate A is evidenced may Gate B begin.

## Research basis

See [RESEARCH.md](RESEARCH.md). Primary guiding references remain Chaigne & Askenfelt, Bensa et al., Stulov, Chabassier et al., Ege & Chaigne, Boutillon & Ege, Suzuki, Miranda Valiente et al.
