#include "physics/PianoEngine.h"
#include <algorithm>
#include <cmath>

namespace gpupiano {

bool PianoEngine::prepare (double sampleRateHz, int numVoices)
{
    if (sampleRateHz <= 0.0)
        return false;

    sampleRate_ = sampleRateHz;
    numVoices_  = std::clamp (numVoices, 1, kMaxVoices);

    if (! board_.prepare (sampleRateHz, 16))
        return false;

    HammerFeltParams hammer;
    for (int v = 0; v < numVoices_; ++v)
    {
        auto& voice = voices_[static_cast<size_t>(v)];
        // Pre-allocate with a neutral mid-range course so modes exist
        std::array<StringPhysicalParams, CoupledPianoCourse::kMaxStrings> strings {};
        int n = 0;
        PianoScale::fillCourseParams (60, strings, n); // C4 placeholder
        if (! voice.course.prepare (sampleRateHz, strings, n, hammer))
            return false;
        voice.course.attachSoundboard (&board_, 0.5);
        voice.midiNote = -1;
        voice.active   = false;
        voice.ageSamples = 0;
    }

    reset();
    return true;
}

void PianoEngine::reset()
{
    board_.reset();
    lastRadiation_ = 0.0;
    for (int v = 0; v < numVoices_; ++v)
    {
        voices_[static_cast<size_t>(v)].course.reset();
        voices_[static_cast<size_t>(v)].midiNote = -1;
        voices_[static_cast<size_t>(v)].active = false;
        voices_[static_cast<size_t>(v)].ageSamples = 0;
    }
}

int PianoEngine::findFreeVoice() const noexcept
{
    // Prefer truly free, else oldest active (steal)
    int freeIdx = -1;
    int oldestIdx = 0;
    int oldestAge = -1;
    for (int v = 0; v < numVoices_; ++v)
    {
        const auto& voice = voices_[static_cast<size_t>(v)];
        if (! voice.active)
        {
            freeIdx = v;
            break;
        }
        if (voice.ageSamples > oldestAge)
        {
            oldestAge = voice.ageSamples;
            oldestIdx = v;
        }
    }
    return (freeIdx >= 0) ? freeIdx : oldestIdx;
}

int PianoEngine::findVoiceByMidi (int midiNote) const noexcept
{
    for (int v = 0; v < numVoices_; ++v)
    {
        const auto& voice = voices_[static_cast<size_t>(v)];
        if (voice.active && voice.midiNote == midiNote)
            return v;
    }
    return -1;
}

void PianoEngine::noteOn (int midiNote, float velocity01)
{
    if (midiNote < PianoScale::kLowestMidi || midiNote > PianoScale::kHighestMidi)
        return;

    // Retrigger same note if already active
    int idx = findVoiceByMidi (midiNote);
    if (idx < 0)
        idx = findFreeVoice();

    auto& voice = voices_[static_cast<size_t>(idx)];

    std::array<StringPhysicalParams, CoupledPianoCourse::kMaxStrings> strings {};
    int n = 0;
    if (! PianoScale::fillCourseParams (midiNote, strings, n))
        return;

    HammerFeltParams hammer;
    if (! voice.course.prepare (sampleRate_, strings, n, hammer))
        return;

    const double keyPos = (midiNote - PianoScale::kLowestMidi)
                        / static_cast<double> (PianoScale::kHighestMidi - PianoScale::kLowestMidi);
    voice.course.attachSoundboard (&board_, keyPos);

    // Map MIDI velocity [0,1] → hammer speed (m/s). Typical range ~0.5–4 m/s.
    const double vel = 0.5 + 3.5 * std::clamp (static_cast<double>(velocity01), 0.0, 1.0);
    voice.course.noteOn (vel);
    voice.midiNote   = midiNote;
    voice.active     = true;
    voice.ageSamples = 0;
}

void PianoEngine::noteOff (int midiNote)
{
    const int idx = findVoiceByMidi (midiNote);
    if (idx < 0)
        return;
    voices_[static_cast<size_t>(idx)].course.noteOff();
}

double PianoEngine::renderNextSample()
{
    for (int v = 0; v < numVoices_; ++v)
    {
        auto& voice = voices_[static_cast<size_t>(v)];
        if (! voice.active)
            continue;

        voice.course.renderNextSample();
        ++voice.ageSamples;

        if (! voice.course.isActive())
        {
            voice.active = false;
            voice.midiNote = -1;
        }
    }

    board_.renderNextSample();
    lastRadiation_ = board_.radiationProxy();
    return lastRadiation_;
}

int PianoEngine::activeVoiceCount() const noexcept
{
    int count = 0;
    for (int v = 0; v < numVoices_; ++v)
        if (voices_[static_cast<size_t>(v)].active)
            ++count;
    return count;
}

double PianoEngine::totalStoredEnergy() const noexcept
{
    double E = board_.storedEnergy();
    for (int v = 0; v < numVoices_; ++v)
    {
        const auto& voice = voices_[static_cast<size_t>(v)];
        if (voice.active)
            E += voice.course.storedEnergyJoules();
    }
    return E;
}

} // namespace gpupiano
