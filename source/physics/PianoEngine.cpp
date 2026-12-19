#include "physics/PianoEngine.h"
#include <algorithm>
#include <cmath>

namespace bpbp1 {

bool PianoEngine::prepare (double sampleRateHz, int numVoices)
{
    // Accept design range [44.1 kHz, 384 kHz]
    if (! isSupportedSampleRate (sampleRateHz))
        return false;

    sampleRate_ = sampleRateHz;
    numVoices_  = std::clamp (numVoices, 1, kMaxVoices);

    if (! voices_)
        voices_ = std::make_unique<std::array<Voice, kMaxVoices>>();

    if (! board_.prepare (sampleRateHz, 24))
        return false;

    HammerFeltParams hammer;
    for (int v = 0; v < numVoices_; ++v)
    {
        auto& voice = (*voices_)[static_cast<size_t>(v)];
        std::array<StringPhysicalParams, CoupledPianoCourse::kMaxStrings> strings {};
        int n = 0;
        PianoScale::fillCourseParams (60, strings, n);
        if (! voice.course.prepare (sampleRateHz, strings, n, hammer))
            return false;
        voice.course.attachSoundboard (&board_, 0.5);
        voice.midiNote = -1;
        voice.preparedMidi = -1;
        voice.active   = false;
        voice.releasePending = false;
        voice.sostenutoHeld = false;
        voice.ageSamples = 0;
    }

    reset();
    return true;
}

void PianoEngine::reset()
{
    board_.reset();
    lastRadiation_ = 0.0;
    lastPan_ = 0.5;
    if (! voices_)
        return;
    for (int v = 0; v < numVoices_; ++v)
    {
        (*voices_)[static_cast<size_t>(v)].course.reset();
        (*voices_)[static_cast<size_t>(v)].midiNote = -1;
        (*voices_)[static_cast<size_t>(v)].preparedMidi = -1;
        (*voices_)[static_cast<size_t>(v)].active = false;
        (*voices_)[static_cast<size_t>(v)].releasePending = false;
        (*voices_)[static_cast<size_t>(v)].sostenutoHeld = false;
        (*voices_)[static_cast<size_t>(v)].ageSamples = 0;
    }
    sustainPedalDepth_ = 0.0f;
    softPedalDepth_ = 0.0f;
    sostenutoPedal_ = false;
}

int PianoEngine::findFreeVoice() const noexcept
{
    if (! voices_ || numVoices_ <= 0)
        return 0;
    int freeIdx = -1;
    int stealIdx = 0;
    double stealScore = -1.0; // higher = better steal candidate
    for (int v = 0; v < numVoices_; ++v)
    {
        const auto& voice = (*voices_)[static_cast<size_t>(v)];
        if (! voice.active)
        {
            freeIdx = v;
            break;
        }
        // Prefer quiet (low energy) and old voices
        const double E = std::max (1e-18, voice.course.storedEnergyJoules());
        const double score = static_cast<double> (voice.ageSamples) / E;
        if (score > stealScore)
        {
            stealScore = score;
            stealIdx = v;
        }
    }
    return (freeIdx >= 0) ? freeIdx : stealIdx;
}

int PianoEngine::findVoiceByMidi (int midiNote) const noexcept
{
    if (! voices_)
        return -1;
    for (int v = 0; v < numVoices_; ++v)
    {
        const auto& voice = (*voices_)[static_cast<size_t>(v)];
        if (voice.active && voice.midiNote == midiNote)
            return v;
    }
    return -1;
}

void PianoEngine::noteOn (int midiNote, float velocity01)
{
    if (! voices_)
        return;
    if (midiNote < PianoScale::kLowestMidi || midiNote > PianoScale::kHighestMidi)
        return;

    int idx = findVoiceByMidi (midiNote);
    if (idx < 0)
        idx = findFreeVoice();

    auto& voice = (*voices_)[static_cast<size_t>(idx)];

    std::array<StringPhysicalParams, CoupledPianoCourse::kMaxStrings> strings {};
    int n = 0;
    if (! PianoScale::fillCourseParams (midiNote, strings, n))
        return;

    HammerFeltParams hammer;
    PianoScale::fillHammerParams (midiNote, hammer);
    // Soft pedal: slightly softer felt (una corda spectrum proxy, PROVISIONAL)
    if (softPedalDepth_ > 0.0f)
    {
        const double s = static_cast<double> (std::clamp (softPedalDepth_, 0.0f, 1.0f));
        hammer.f0Newtons *= (1.0 - 0.22 * s);
        hammer.exponentP  = std::max (2.05, hammer.exponentP - 0.08 * s);
    }

    // Rebuild modal bank only when this voice switches key (RT-friendly for repeats)
    if (voice.preparedMidi != midiNote)
    {
        if (! voice.course.prepare (sampleRate_, strings, n, hammer))
            return;
        voice.preparedMidi = midiNote;
        const double keyPos = (midiNote - PianoScale::kLowestMidi)
                            / static_cast<double> (PianoScale::kHighestMidi - PianoScale::kLowestMidi);
        voice.course.attachSoundboard (&board_, keyPos);
    }
    else
    {
        voice.course.setHammerParams (hammer);
    }

    // Piano hammer speeds ~0.5 m/s (pp) to ~4 m/s (fff); map MIDI velocity 0..1
    const double u = std::clamp (static_cast<double>(velocity01), 0.0, 1.0);
    double vel = 0.4 + 3.6 * u * u; // quadratic: more resolution in soft range
    // Soft pedal (una corda proxy): continuous depth → hammer speed (PROVISIONAL)
    if (softPedalDepth_ > 0.0f)
        vel *= (1.0 - 0.45 * static_cast<double> (std::clamp (softPedalDepth_, 0.0f, 1.0f)));
    // Extreme treble: cap absolute hammer speed (PROVISIONAL numerical guard)
    if (midiNote >= 96)
        vel = std::min (vel, 1.8 + 0.6 * u);
    voice.course.noteOn (vel);
    voice.midiNote       = midiNote;
    voice.active         = true;
    voice.releasePending = false;
    voice.sostenutoHeld  = false;
    voice.ageSamples     = 0;
}

void PianoEngine::noteOff (int midiNote)
{
    const int idx = findVoiceByMidi (midiNote);
    if (idx < 0)
        return;
    auto& voice = (*voices_)[static_cast<size_t>(idx)];
    // Sustain / sostenuto hold: defer damper until pedal up
    if (sustainPedalDepth_ >= 0.5f || voice.sostenutoHeld)
    {
        voice.releasePending = true;
        return;
    }
    // Half-pedal: partial damper (depth 0 → full mute, ~0.5 → light)
    if (sustainPedalDepth_ > 0.02f)
    {
        const double amount = 1.0 - static_cast<double> (sustainPedalDepth_);
        voice.course.noteOffWithDamper (amount);
    }
    else
        voice.course.noteOff();
    voice.releasePending = false;
}

void PianoEngine::setSustainPedal (bool down) noexcept
{
    setSustainPedalDepth (down ? 1.0f : 0.0f);
}

void PianoEngine::setSustainPedalDepth (float depth01) noexcept
{
    const float d = std::clamp (depth01, 0.0f, 1.0f);
    const bool wasHeld = sustainPedalDepth_ >= 0.5f;
    const bool nowHeld = d >= 0.5f;
    sustainPedalDepth_ = d;
    if (! voices_)
        return;

    if (wasHeld && ! nowHeld)
    {
        for (int v = 0; v < numVoices_; ++v)
        {
            auto& voice = (*voices_)[static_cast<size_t>(v)];
            if (voice.active && voice.releasePending && ! voice.sostenutoHeld)
            {
                if (d > 0.02f)
                    voice.course.noteOffWithDamper (1.0 - static_cast<double> (d));
                else
                    voice.course.noteOff();
                voice.releasePending = false;
            }
        }
    }
    else if (! nowHeld && d > 0.02f)
    {
        // Continuous half-pedal: adjust damper on already-releasing voices
        const double amount = 1.0 - static_cast<double> (d);
        for (int v = 0; v < numVoices_; ++v)
        {
            auto& voice = (*voices_)[static_cast<size_t>(v)];
            if (voice.active && ! voice.sostenutoHeld)
                voice.course.setDamperTarget (amount);
        }
    }
}

void PianoEngine::setSoftPedal (bool down) noexcept
{
    softPedalDepth_ = down ? 1.0f : 0.0f;
}

void PianoEngine::setSoftPedalDepth (float depth01) noexcept
{
    softPedalDepth_ = std::clamp (depth01, 0.0f, 1.0f);
}

void PianoEngine::setSostenutoPedal (bool down) noexcept
{
    if (sostenutoPedal_ == down)
        return;
    sostenutoPedal_ = down;
    if (! voices_)
        return;
    if (down)
    {
        // Capture currently sounding notes (not already releasing)
        for (int v = 0; v < numVoices_; ++v)
        {
            auto& voice = (*voices_)[static_cast<size_t>(v)];
            if (voice.active && ! voice.releasePending)
                voice.sostenutoHeld = true;
        }
    }
    else
    {
        // Release sostenuto-held notes that already received noteOff
        for (int v = 0; v < numVoices_; ++v)
        {
            auto& voice = (*voices_)[static_cast<size_t>(v)];
            if (voice.sostenutoHeld)
            {
                voice.sostenutoHeld = false;
                if (voice.active && voice.releasePending && sustainPedalDepth_ < 0.5f)
                {
                    voice.course.noteOff();
                    voice.releasePending = false;
                }
            }
        }
    }
}

double PianoEngine::renderNextSample()
{
    double L = 0.0, R = 0.0;
    renderNextSampleStereo (L, R);
    return 0.5 * (L + R);
}

void PianoEngine::renderNextSampleStereo (double& outL, double& outR)
{
    if (! voices_)
    {
        lastRadiation_ = 0.0;
        lastPan_ = 0.5;
        outL = outR = 0.0;
        return;
    }

    double panAcc = 0.0;
    double panW = 0.0;

    for (int v = 0; v < numVoices_; ++v)
    {
        auto& voice = (*voices_)[static_cast<size_t>(v)];
        if (! voice.active)
            continue;

        voice.course.renderNextSample();
        ++voice.ageSamples;

        const double w = std::max (1e-12, voice.course.storedEnergyJoules());
        const double keyPos = (voice.midiNote - PianoScale::kLowestMidi)
                            / static_cast<double> (PianoScale::kHighestMidi - PianoScale::kLowestMidi);
        panAcc += w * keyPos;
        panW += w;

        if (! voice.course.isActive())
        {
            voice.active = false;
            voice.midiNote = -1;
        }
    }

    if (panW > 0.0)
        lastPan_ = panAcc / panW;

    board_.renderNextSample();
    // Mix board radiation with small direct string contribution (attack presence)
    double stringLeak = 0.0;
    for (int v = 0; v < numVoices_; ++v)
    {
        const auto& voice = (*voices_)[static_cast<size_t>(v)];
        if (voice.active)
            stringLeak += voice.course.stringRadiationProxy();
    }
    const double boardR = board_.radiationProxy();
    // Soft-knee mix; coefficients PROVISIONAL (not calibrated field)
    const double mixed = boardR + 0.08 * std::tanh (stringLeak * 0.15);
    lastRadiation_ = mixed;

    // Equal-power pan from lastPan_ (0=left .. 1=right)
    const double ang = lastPan_ * (0.5 * 3.14159265358979323846);
    const double gL = std::cos (ang);
    const double gR = std::sin (ang);
    outL = lastRadiation_ * gL;
    outR = lastRadiation_ * gR;
}

int PianoEngine::activeVoiceCount() const noexcept
{
    int count = 0;
    if (! voices_)
        return 0;
    for (int v = 0; v < numVoices_; ++v)
        if ((*voices_)[static_cast<size_t>(v)].active)
            ++count;
    return count;
}

double PianoEngine::totalStoredEnergy() const noexcept
{
    double E = board_.storedEnergy();
    if (! voices_)
        return E;
    for (int v = 0; v < numVoices_; ++v)
    {
        const auto& voice = (*voices_)[static_cast<size_t>(v)];
        if (voice.active)
            E += voice.course.storedEnergyJoules();
    }
    return E;
}

} // namespace bpbp1
