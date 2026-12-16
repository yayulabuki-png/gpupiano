#pragma once

#include "physics/CoupledPianoCourse.h"
#include "physics/PianoScale.h"
#include "physics/Soundboard.h"

#include <array>
#include <cstdint>

namespace bpbp1 {

class PianoEngine
{
public:
    static constexpr int kMaxVoices = 256; // design premise: 256-voice polyphony

    bool prepare (double sampleRateHz, int numVoices = 256);
    void reset();

    void noteOn (int midiNote, float velocity01);
    void noteOff (int midiNote);

    double renderNextSample();

    int    activeVoiceCount() const noexcept;
    int    maxVoices() const noexcept { return numVoices_; }
    static constexpr int designMaxVoices() noexcept { return kMaxVoices; }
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

} // namespace bpbp1
