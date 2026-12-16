# Production MIDI course integration audit — initial seed note

## Scope

This document will track the integration of `CoupledPianoCourse` into the production MIDI processor path.

At the moment of repository seed (2026-12-16) there is **no compiled source** and no associated Actions run. The most recent conceptual design is the course-first architecture described in ARCHITECTURE.md and DEVELOPMENT_LOG.md.

## Required production-path properties (target)

- 12+ voices, each owning one `CoupledPianoCourse`.
- One shared hammer per course; 1/2/3 strings taken from scale table.
- Moving bridge coordinate with inertial coupling.
- Unilateral felt contact (Stulov hereditary target; rate-dependent marked PROVISIONAL).
- Bridge drive force → shared spatial soundboard.
- Note-off enables release damping proxy and schedules voice retirement.
- Voice stealing is oldest-voice-first; preparation failure deactivates the voice cleanly.

## Uncalibrated assumptions that must remain explicit

- Bridge mass, resonance, and loss values are provisional until a measured admittance fit exists.
- Unison detuning profile is a documented default envelope, not per-note measured data.
- Hammer mass, gap, felt parameters require instrument-specific fitting.
- Soundboard modal set and radiation weights are provisional until calibrated.
- One-way radiation is acceptable only when bridge loading is absorbed into string parameters (Bank et al. 2010 rationale); full bidirectional coupling remains the long-term target.

## Next required engineering gates

1. Obtain Windows 2022/MSVC build of the skeleton.
2. Gate A regressions green.
3. Gate B (felt) green with energy and contact diagnostics.
4. Gate C (moving bridge + energy balance) green.
5. Full processBlock path (Gate E) with spectral/decay metrics.
6. User listening (Gate F).

No source change or green CI run can change the FAILED status before Gate F.
