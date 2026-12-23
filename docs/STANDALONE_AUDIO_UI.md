# Standalone audio setup and integrated interface

## Scope

The JUCE Standalone build and VST3 share the same custom bpbp1 instrument editor. The editor has two views:

- **Play**: 88-note on-screen MIDI keyboard, live voice count, active sample rate, and callback-block duration.
- **Audio I/O**: in Standalone, a device selector connected to the actual JUCE standalone host device manager. It exposes available driver/device, output-channel, sample-rate, buffer-size, and MIDI-input controls. Buffer and rate choices are supplied by the selected audio driver; unsupported values are not offered.

The standalone host owns and persists the audio setup using JUCE's existing application settings. Device changes go through the same AudioDeviceManager that feeds the processor, so the controls do not create a second audio stream or bypass the JUCE audio callback.

When loaded as VST3, the editor keeps the same visual language but reports that the DAW owns the audio device and block size. It does not expose controls for a host-managed device.

## Realtime and compatibility boundaries

- Audio-device controls exist only when the standalone plugin holder is available.
- The on-screen keyboard writes MIDI events through MidiKeyboardState; it does not call the physical model from the GUI thread.
- The processor merges virtual-keyboard events with host/external MIDI in the normal sample-accurate MIDI path.
- UI telemetry is read through atomics. No UI component accesses the engine's mutable voice pool.
- Buffer milliseconds are shown as callback-block duration (samples / sample rate), not as end-to-end hardware or round-trip latency.
- The audio callback remains free of GUI work, device enumeration, and device-setting operations.

## Windows acceptance checklist

1. Build both bpbp1Plugin_Standalone and bpbp1Plugin_VST3 with the pinned JUCE 8.0.10 toolchain.
2. In Standalone, open Audio I/O and confirm driver/device, sample rate, output channels, and buffer controls are visible.
3. Select each available output driver/device; confirm the active output label follows the actual device.
4. Change buffer sizes and sample rates only among values offered by the active driver; confirm displayed block duration updates.
5. Restart the Standalone app and verify that JUCE restores the selected audio setup.
6. Play notes using the on-screen keyboard and an external MIDI input; confirm note-on/off and sustain/sostenuto/soft pedal handling still use the processor MIDI path.
7. Disconnect/reconnect the selected output and confirm the UI reports no active device and recovers when a device is selected again.
8. Load the VST3 in a host and confirm the Audio I/O page explains that the host controls the device and buffer.
9. Run the complete Windows CI suite and inspect the packaged Standalone executable before any release decision.

Passing compilation or unit tests does not establish acoustic quality. The product verdict remains **FAILED / NOT APPROVED FOR LISTENING OR MUSICAL USE** until physical-model gates and user listening acceptance are complete.
