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

- A4 f1 ≈ 439.8 Hz (ET-aligned mensura)
- peakF ≈ 76–99 N at v≈2.2–2.5 m/s
- contact ≈ 1.3 ms
- hammerWork / bridgeWork diagnostics present
- Windows CI: physics + VST3 + Standalone

## Absolute rule

CI green ≠ listening approval. Verdict stays **FAILED** until Gate F.
