# Development status

## Current verdict

**FAILED / NOT APPROVED FOR LISTENING OR MUSICAL USE**

A minimal modal `CoupledPianoCourse` engine, a literature-informed **PROVISIONAL** 88-key scale table, Gate A regression tests, and a Windows MSVC GitHub Actions workflow now exist. None of this constitutes a piano instrument or a passed gate.

## What exists

| Item | Status |
|------|--------|
| Design documents | Present |
| CMake + C++20 physics library | Present |
| `CoupledPianoCourse` modal engine (basic) | Present (scaffolding) |
| `PianoScale` 88-key table | Present – **PROVISIONAL** (not measured Estonia-Minion) |
| Gate A tests (frequency, inharmonicity direction, energy finite) | Present |
| Windows Actions workflow | Present |
| Moving-bridge admittance / energy-consistent coupling | Missing |
| Stulov hereditary felt | Missing (rate-dependent PROVISIONAL only) |
| Soundboard + radiation | Missing |
| JUCE processor / VST3 / Standalone | Missing |
| Measured scale / bridge / board data | Missing |
| Listening binary | None |

## Immediate next work

1. Wait for first Windows CI run result and record the exact Gate A numbers.
2. Replace PROVISIONAL scale with a documented measured mensura if available.
3. Implement proper moving-endpoint bridge + discrete energy balance (Gate C).
4. Replace rate-dependent felt with Stulov state-space form (Gate B).
5. Only then proceed to soundboard / processBlock path.

## Absolute rule

CI “passed” is runner telemetry. Project verdict stays **FAILED** until Gate F (user listening acceptance).
