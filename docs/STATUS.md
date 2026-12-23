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

## Application interface

- Shared custom JUCE editor for Standalone and VST3.
- Standalone Audio I/O page is bound to JUCE's actual standalone device manager and exposes device/driver, output channels, sample rate, and driver-supported buffer sizes.
- Integrated 88-note virtual keyboard routes through MidiKeyboardState and the existing sample-accurate processor MIDI path.
- VST3 reports host-owned audio configuration rather than presenting controls it cannot apply.
- Buffer duration telemetry is callback-block duration, not round-trip latency.
- Windows x64 CI now passes physics/tests, VST3 + Standalone builds, CTest, diagnostics, and artifact upload (workflow run `51340420780`, head `c686b129`).
- Physical Windows device switching, persistence, external MIDI-input, and VST3-host checks remain required acceptance tests; CI does not validate real audio hardware.

## Physics snapshot (PROVISIONAL)

- A4 f1 ≈ 439.8 Hz; B2/B3 inharm reported; contact ~1.27 ms; peakF ~80 N (A4)
- Asymmetric felt τ (load/unload); velocity-dependent contact position
- Ramped damper; half-pedal (CC64 depth); register bridge mobility
- Unison 0.9–6¢; shared modal soundboard (24 modes) + string radiation leak
- Sample-accurate MIDI; Windows x64 CI: **PASS** (physics/tests + VST3 + Standalone)
- CC64 sustain / half-pedal; CC66 sostenuto; CC67 soft (velocity + felt soften)
- Stereo equal-power pan from energy-weighted key position

## Gates

| Gate | Status |
|------|--------|
| A modal/ET | partial (tests green; EI×40; tension retune; scale unmeasured) |
| B contact/felt | partial (~1.27 ms A4; Stulov-ish hereditary + asymmetric τ) |
| C energy/bridge | partial (drift ~0.07; conservative mode isolates board) |
| D soundboard | partial (24 modes; spatial residue; force-weighted pos) |
| E processBlock | partial (pedals + stereo + 256 poly + 384 kHz; virtual MIDI path built/tested; physical MIDI/audio acceptance pending) |
| F listening | not started |

## Absolute rule

CI green ≠ listening approval. Verdict stays **FAILED** until Gate F.
