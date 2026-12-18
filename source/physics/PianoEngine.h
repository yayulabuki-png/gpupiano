#pragma once

#include "physics/CoupledPianoCourse.h"
#include "physics/PianoScale.h"
#include "physics/Soundboard.h"
#include "physics/AudioIOConfig.h"

#include <array>
#include <cstdint>
#include <memory>

namespace bpbp1 {

class PianoEngine
{
public:
    static constexpr int kMaxVoices = 256; // design premise: 256-voice polyphony

    // Design premises: 16/24/32-bit depth selectable; sample rate up to 384 kHz.
    static constexpr double designMaxSampleRateHz() noexcept { return kMaxSampleRateHz; }
    static constexpr double designMinSampleRateHz() noexcept { return kMinSampleRateHz; }

    bool prepare (double sampleRateHz, int numVoices = 256);
    double sampleRateHz() const noexcept { return sampleRate_; }
    void reset();

    void noteOn (int midiNote, float velocity01);
    void noteOff (int midiNote);
    void setSustainPedal (bool down) noexcept;
    void setSustainPedalDepth (float depth01) noexcept;
    bool sustainPedal() const noexcept { return sustainPedalDepth_ >= 0.5f; }
    float sustainPedalDepth() const noexcept { return sustainPedalDepth_; }
    void setSoftPedal (bool down) noexcept;
    void setSoftPedalDepth (float depth01) noexcept;
    bool softPedal() const noexcept { return softPedalDepth_ > 0.01f; }
    float softPedalDepth() const noexcept { return softPedalDepth_; }

    // Sostenuto (CC66): freezes currently held notes; later notes not held
    void setSostenutoPedal (bool down) noexcept;
    bool sostenutoPedal() const noexcept { return sostenutoPedal_; }

    double renderNextSample();
    // Stereo: key-position pan of radiation proxy (PROVISIONAL, not calibrated field)
    void   renderNextSampleStereo (double& outL, double& outR);

    int    activeVoiceCount() const noexcept;
    int    maxVoices() const noexcept { return numVoices_; }
    static constexpr int designMaxVoices() noexcept { return kMaxVoices; }
    double lastRadiation() const noexcept { return lastRadiation_; }
    double totalStoredEnergy() const noexcept;

private:
    struct Voice
    {
        CoupledPianoCourse course;
        int  midiNote       { -1 };
        int  preparedMidi   { -1 }; // last scale/modes built for this voice
        bool active         { false };
        bool releasePending { false }; // noteOff while sustain held
        bool sostenutoHeld  { false }; // captured by sostenuto pedal
        int  ageSamples     { 0 };
    };

    double sampleRate_ { 48000.0 };
    int    numVoices_  { 0 };
    float  sustainPedalDepth_ { 0.0f };
    float  softPedalDepth_ { 0.0f };
    bool   sostenutoPedal_ { false };
    // Heap pool: full 256-voice state is too large for stack frames
    std::unique_ptr<std::array<Voice, kMaxVoices>> voices_;
    Soundboard board_;
    double lastRadiation_ { 0.0 };
    double lastPan_ { 0.5 }; // 0=left .. 1=right, force-weighted active keys

    int findFreeVoice() const noexcept;
    int findVoiceByMidi (int midiNote) const noexcept;
};

} // namespace bpbp1
