#include "physics/PianoScale.h"
#include <cmath>

namespace gpupiano {

// ---------------------------------------------------------------------------
// PROVISIONAL placeholder table.
// Real implementation must load a documented scale (Estonia-Minion or measured).
// Values below are deliberately incomplete and marked for replacement.
// ---------------------------------------------------------------------------
const std::array<ScaleEntry, PianoScale::kNumKeys> PianoScale::table_ = [] {
    std::array<ScaleEntry, kNumKeys> t {};
    for (int i = 0; i < kNumKeys; ++i)
    {
        const int midi = kLowestMidi + i;
        t[static_cast<size_t> (i)].midiNote = midi;
        t[static_cast<size_t> (i)].numStrings = (midi < 33 ? 1 : (midi < 69 ? 2 : 3)); // rough illustration only
        // All physical values left at zero → any caller must treat them as uncalibrated.
    }
    return t;
}();

const ScaleEntry* PianoScale::entryForMidi (int midiNote) noexcept
{
    if (midiNote < kLowestMidi || midiNote > kHighestMidi)
        return nullptr;
    return &table_[static_cast<size_t> (midiNote - kLowestMidi)];
}

bool PianoScale::fillCourseParams (int midiNote,
                                   std::array<StringPhysicalParams, CoupledPianoCourse::kMaxStrings>& outStrings,
                                   int& outNumStrings) noexcept
{
    const ScaleEntry* e = entryForMidi (midiNote);
    if (e == nullptr || e->lengthMetres <= 0.0)
        return false;

    outNumStrings = e->numStrings;
    // TODO: apply documented unison detuning profile (Kirk / measured cents)
    for (int s = 0; s < outNumStrings; ++s)
    {
        auto& p = outStrings[static_cast<size_t> (s)];
        p.lengthMetres        = e->lengthMetres;
        p.tensionNewtons      = e->tensionNewtons;
        p.linearDensityKgPerM = e->linearDensityKgPerM;
        // EI ≈ E * π r⁴ / 4 for steel core (E = 200 GPa) — provisional
        const double r = 0.5 * e->coreDiameterMetres;
        p.bendingStiffnessNm2 = 200e9 * 3.14159265358979323846 * r * r * r * r / 4.0;
        p.detuneRatio         = 1.0; // TODO: cents spread
        p.sigma0              = 0.0; // TODO: Bensa-style fit
        p.sigma1              = 0.0;
    }
    return true;
}

} // namespace gpupiano
