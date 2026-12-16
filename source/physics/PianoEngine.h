#pragma once

#include "physics/CoupledPianoCourse.h"
#include "physics/PianoScale.h"
#include "physics/Soundboard.h"

#include <array>
#include <cstdint>

namespace gpupiano {

/**
 * Multi-voice piano engine (diagnostic / offline path).
 *
 * Pre-allocates a fixed pool of CoupledPianoCourse voices and one shared
 * Soundboard. Designed for real-time safety: no allocation in render.
 *
 * PROVISIONAL. Not a JUCE AudioProcessor. Project remains FAILED.
 */
class PianoEngine
{
public:
    static constexpr int kMaxVoices = 16;

    bool prepare (double sampleRateHz, int numVoices = 12);
    void reset();

    /** MIDI note-on. Velocity in [0,1] is mapped to hammer speed (m/s). */
    void noteOn (int midiNote, float velocity01);

    void noteOff (int midiNote);

    /** Advance one sample; returns radiation proxy (NOT calibrated Pa). */
    double renderNextSample();

    int    activeVoiceCount() const noexcept;
    double lastRadiation() const noexcept { return lastRadiation_; }
    double totalStoredEnergy() const noexcept;

private:
    struct Voice
    {
        CoupledPianoCourse course;
        int  midiNote   { -1 };
        bool active     { false };
        int  ageSamples { 0 };
    };

    double sampleRate_ { 48000.0 };
    int    numVoices_  { 0 };
    std::array<Voice, kMaxVoices> voices_ {};
    Soundboard board_;
    double lastRadiation_ { 0.0 };

    int findFreeVoice() const noexcept;
    int findVoiceByMidi (int midiNote) const noexcept;
};

} // namespace gpupiano
