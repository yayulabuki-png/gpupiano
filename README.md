# bpbp1

**Sample-free physical modeling piano engine**  
Windows x64 Standalone + VST3  
JUCE 8.0.10 · C++20 · GitHub Actions (Windows/MSVC only)

> **Current project verdict: FAILED / NOT APPROVED FOR LISTENING OR MUSICAL USE**  
> Until the final product passes independent physical validation **and** explicit user listening acceptance, every build, test, intermediate result, and artifact is classified as **FAILED**.

## What this is

Real-time stiff-string + shared hammer + moving-bridge + reduced soundboard path.  
No samples, wavetables, IR, FM, or cosmetic EQ to hide model defects.

## Build (physics / tests only)

```bash
cmake -B build -DBPBP1_BUILD_TESTS=ON -DBPBP1_BUILD_STANDALONE=OFF -DBPBP1_BUILD_VST3=OFF
cmake --build build --config Release
ctest --test-dir build -C Release -V
```

JUCE plugin/standalone targets require `libs/JUCE` (not bundled).

## Status

See `docs/STATUS.md`. Namespace and targets: `bpbp1`.


## Standalone interface

The Standalone and VST3 formats share a custom JUCE instrument interface. Standalone includes an Audio I/O page for selecting the audio driver/output device, driver-reported sample rates and buffer sizes, plus an 88-note virtual keyboard. The engine supports 44.1–384 kHz; the selector does not filter driver rates to that range. VST3 shows the host-managed audio configuration instead. See docs/STANDALONE_AUDIO_UI.md for the interface contract and Windows acceptance checklist.

The new interface is not a listening release: the project verdict remains FAILED / NOT APPROVED FOR LISTENING OR MUSICAL USE until the physical-model gates and listening acceptance are complete.
