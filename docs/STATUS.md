# Development status

## Current verdict

**FAILED / NOT APPROVED FOR LISTENING OR MUSICAL USE**

Project and product name: **bpbp1**.

## Design premises

| Premise | Spec |
|---------|------|
| Polyphony | **256 voices** (heap-allocated pool) |
| Sample rate | **44.1 kHz – 384 kHz** |
| Bit depth | **16 / 24 / 32 bit** (host preference; internal float32/64) |
| Real-time | No heap allocation in render/processBlock |

## Physics snapshot (PROVISIONAL)

- A4 f1 ≈ 439.8 Hz; contact ~1.3 ms; register peakF < 500 N
- Ramped damper; register bridge mobility; unison 0.8–6¢
- Shared modal soundboard + radiation proxy (uncalibrated)
- CC64 sustain; CC67 continuous soft pedal
- Sample-accurate MIDI in processBlock
- Windows CI: physics + VST3 + Standalone

## Gates

| Gate | Status |
|------|--------|
| A modal/ET | partial (tests green, scale unmeasured) |
| B contact/felt | partial (~1.3 ms A4) |
| C energy/bridge | partial (drift < 0.25) |
| D soundboard | partial (modal fixture) |
| E processBlock | skeleton + pedals |
| F listening | not started |

## Absolute rule

CI green ≠ listening approval. Verdict stays **FAILED** until Gate F.
