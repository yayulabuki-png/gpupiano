#include "physics/PianoScale.h"
#include <cmath>

namespace bpbp1 {

namespace {
ScaleEntry make (int midi, int nStr, double L, double T, double mu, double dCore)
{
    ScaleEntry e;
    e.midiNote = midi;
    e.numStrings = nStr;
    e.lengthMetres = L;
    e.tensionNewtons = T;
    e.linearDensityKgPerM = mu;
    e.coreDiameterMetres = dCore;
    return e;
}
} // namespace

const std::array<ScaleEntry, PianoScale::kNumKeys> PianoScale::table_ = [] {
    std::array<ScaleEntry, kNumKeys> t {};

    t[0]  = make (21, 1, 2.00, 1600.0, 0.040, 0.0018);
    t[1]  = make (22, 1, 1.95, 1580.0, 0.037, 0.0017);
    t[2]  = make (23, 1, 1.90, 1560.0, 0.034, 0.0016);

    for (int i = 3; i <= 14; ++i)
    {
        const double frac = (i - 3) / 12.0;
        t[static_cast<size_t>(i)] = make (21 + i, 1,
            1.85 - 0.28 * frac, 1550.0 - 80.0 * frac,
            0.030 - 0.010 * frac, 0.00150 - 0.00025 * frac);
    }
    for (int i = 15; i <= 26; ++i)
    {
        const double frac = (i - 15) / 12.0;
        const int nStr = (i < 21) ? 1 : 2;
        t[static_cast<size_t>(i)] = make (21 + i, nStr,
            1.55 - 0.32 * frac, 1450.0 - 100.0 * frac,
            0.018 - 0.007 * frac, 0.00120 - 0.00020 * frac);
    }
    for (int i = 27; i <= 38; ++i)
    {
        const double frac = (i - 27) / 12.0;
        t[static_cast<size_t>(i)] = make (21 + i, 2,
            1.20 - 0.28 * frac, 1300.0 - 80.0 * frac,
            0.010 - 0.003 * frac, 0.00100 - 0.00012 * frac);
    }
    // C4–B4 — PROVISIONAL; ideal f0 near ET (A4 index 48 → ~440 Hz)
    for (int i = 39; i <= 50; ++i)
    {
        const double frac = (i - 39) / 12.0;
        const int nStr = (i < 45) ? 2 : 3;
        t[static_cast<size_t>(i)] = make (21 + i, nStr,
            0.70 - 0.12 * frac,
            1220.0 - 25.0 * frac,
            0.0046 - 0.0006 * frac,
            0.00080 - 0.00005 * frac);
    }
    for (int i = 51; i <= 62; ++i)
    {
        const double frac = (i - 51) / 12.0;
        t[static_cast<size_t>(i)] = make (21 + i, 3,
            0.50 - 0.12 * frac, 1050.0 - 40.0 * frac,
            0.0032 - 0.0010 * frac, 0.00070 - 0.00006 * frac);
    }
    for (int i = 63; i <= 74; ++i)
    {
        const double frac = (i - 63) / 12.0;
        t[static_cast<size_t>(i)] = make (21 + i, 3,
            0.36 - 0.09 * frac, 950.0 - 35.0 * frac,
            0.0021 - 0.0007 * frac, 0.00060 - 0.00005 * frac);
    }
    for (int i = 75; i <= 87; ++i)
    {
        const double frac = (i - 75) / 13.0;
        t[static_cast<size_t>(i)] = make (21 + i, 3,
            0.25 - 0.07 * frac, 880.0 - 35.0 * frac,
            0.0013 - 0.0005 * frac, 0.00050 - 0.00005 * frac);
    }
    return t;
}();

const ScaleEntry* PianoScale::entryForMidi (int midiNote) noexcept
{
    if (midiNote < kLowestMidi || midiNote > kHighestMidi)
        return nullptr;
    return &table_[static_cast<size_t> (midiNote - kLowestMidi)];
}

double PianoScale::unisonSpreadCents (int midiNote) noexcept
{
    if (midiNote <= 50) return 1.0;
    if (midiNote <= 89)
        return 1.0 + (midiNote - 50) / (89.0 - 50.0);
    return 2.0 + 3.0 * (midiNote - 89) / (108.0 - 89.0);
}

double PianoScale::hammerMassKg (int midiNote) noexcept
{
    if (midiNote < kLowestMidi || midiNote > kHighestMidi)
        return 0.009;
    const double t = (midiNote - kLowestMidi)
                   / static_cast<double> (kHighestMidi - kLowestMidi);
    return 0.011 - 0.006 * t;
}

double PianoScale::contactPositionRatio (int midiNote) noexcept
{
    if (midiNote < kLowestMidi || midiNote > kHighestMidi)
        return 0.12;
    const double t = (midiNote - kLowestMidi)
                   / static_cast<double> (kHighestMidi - kLowestMidi);
    return 0.12 + 0.04 * t;
}

bool PianoScale::fillCourseParams (int midiNote,
                                   std::array<StringPhysicalParams, CoupledPianoCourse::kMaxStrings>& outStrings,
                                   int& outNumStrings) noexcept
{
    const ScaleEntry* e = entryForMidi (midiNote);
    if (e == nullptr || e->lengthMetres <= 0.0 || e->linearDensityKgPerM <= 0.0)
        return false;

    outNumStrings = e->numStrings;
    const double spread = unisonSpreadCents (midiNote);
    const double half = spread * 0.5;

    for (int s = 0; s < outNumStrings; ++s)
    {
        auto& p = outStrings[static_cast<size_t> (s)];
        p.lengthMetres        = e->lengthMetres;
        p.tensionNewtons      = e->tensionNewtons;
        p.linearDensityKgPerM = e->linearDensityKgPerM;

        const double r = 0.5 * e->coreDiameterMetres;
        p.bendingStiffnessNm2 = kSteelYoungModulus * 3.14159265358979323846 * r * r * r * r / 4.0;

        double cents = 0.0;
        if (outNumStrings == 2)
            cents = (s == 0) ? -half : +half;
        else if (outNumStrings == 3)
            cents = (s == 0) ? -half : (s == 1) ? 0.0 : +half;

        p.detuneRatio = std::pow (2.0, cents / 1200.0);

        const double f0Approx = 440.0 * std::pow (2.0, (midiNote - 69) / 12.0);
        p.sigma0 = 0.0044 * f0Approx - 0.04;
        if (p.sigma0 < 0.05) p.sigma0 = 0.05;
        p.sigma1 = 1.0e-6 * f0Approx + 1.0e-5;
    }
    return true;
}

} // namespace bpbp1
