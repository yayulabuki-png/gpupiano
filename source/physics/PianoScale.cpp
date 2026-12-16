#include "physics/PianoScale.h"
#include <cmath>

namespace gpupiano {

namespace {

// Helper to build one entry.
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

// ---------------------------------------------------------------------------
// PROVISIONAL 88-key physical scale.
//
// Literature-informed order-of-magnitude estimates for a ~9-ft grand
// (speaking lengths, tensions, linear densities).
// NOT measured Estonia-Minion (or any named instrument) data.
// Values chosen so that the ideal-string fundamental falls near equal-tempered
// pitch; bending stiffness then produces natural inharmonicity.
// Replace with a documented measured mensura before any acoustic claim.
//
// Sources of typical ranges (not direct table copy):
//   - Chabassier technical reports / thesis parameter tables
//   - Bensa et al. (2003) loss trends
//   - Common published grand-piano scale summaries
// ---------------------------------------------------------------------------
const std::array<ScaleEntry, PianoScale::kNumKeys> PianoScale::table_ = [] {
    std::array<ScaleEntry, kNumKeys> t {};

    // A0–B0 (wound, 1 string) – long speaking length, high μ
    t[0]  = make (21, 1, 2.00, 1600.0, 0.040, 0.0018); // A0 ~27.5 Hz
    t[1]  = make (22, 1, 1.95, 1580.0, 0.037, 0.0017);
    t[2]  = make (23, 1, 1.90, 1560.0, 0.034, 0.0016);

    // C1–B1
    for (int i = 3; i <= 14; ++i)
    {
        const double frac = (i - 3) / 12.0;
        t[static_cast<size_t>(i)] = make (21 + i, 1,
            1.85 - 0.28 * frac,
            1550.0 - 80.0 * frac,
            0.030 - 0.010 * frac,
            0.00150 - 0.00025 * frac);
    }

    // C2–B2 (transition toward 2 strings)
    for (int i = 15; i <= 26; ++i)
    {
        const double frac = (i - 15) / 12.0;
        const int nStr = (i < 21) ? 1 : 2;
        t[static_cast<size_t>(i)] = make (21 + i, nStr,
            1.55 - 0.32 * frac,
            1450.0 - 100.0 * frac,
            0.018 - 0.007 * frac,
            0.00120 - 0.00020 * frac);
    }

    // C3–B3 (2 strings)
    for (int i = 27; i <= 38; ++i)
    {
        const double frac = (i - 27) / 12.0;
        t[static_cast<size_t>(i)] = make (21 + i, 2,
            1.20 - 0.28 * frac,
            1300.0 - 80.0 * frac,
            0.010 - 0.003 * frac,
            0.00100 - 0.00012 * frac);
    }

    // C4–B4 (2→3 strings)  — A4 is midi 69 → index 48
    // Target ideal f0 ≈ 440 Hz → L ≈ 0.65 m, T/μ ≈ (2 L f0)^2
    for (int i = 39; i <= 50; ++i)
    {
        const double frac = (i - 39) / 12.0;
        const int nStr = (i < 45) ? 2 : 3;
        t[static_cast<size_t>(i)] = make (21 + i, nStr,
            0.78 - 0.18 * frac,
            1100.0 - 60.0 * frac,
            0.0058 - 0.0016 * frac,
            0.00085 - 0.00008 * frac);
    }

    // C5–B5 (3 strings)
    for (int i = 51; i <= 62; ++i)
    {
        const double frac = (i - 51) / 12.0;
        t[static_cast<size_t>(i)] = make (21 + i, 3,
            0.55 - 0.14 * frac,
            1000.0 - 50.0 * frac,
            0.0038 - 0.0012 * frac,
            0.00072 - 0.00007 * frac);
    }

    // C6–B6
    for (int i = 63; i <= 74; ++i)
    {
        const double frac = (i - 63) / 12.0;
        t[static_cast<size_t>(i)] = make (21 + i, 3,
            0.40 - 0.10 * frac,
            920.0 - 40.0 * frac,
            0.0024 - 0.0008 * frac,
            0.00062 - 0.00006 * frac);
    }

    // C7–C8
    for (int i = 75; i <= 87; ++i)
    {
        const double frac = (i - 75) / 13.0;
        t[static_cast<size_t>(i)] = make (21 + i, 3,
            0.28 - 0.08 * frac,
            850.0 - 40.0 * frac,
            0.0015 - 0.0006 * frac,
            0.00052 - 0.00006 * frac);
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
    // PROVISIONAL default envelope inspired by Kirk (1959) preference range
    // and typical measured spreads: ~1 cent low/mid, rising to ~5 cents in high treble.
    if (midiNote <= 50)
        return 1.0;
    if (midiNote <= 89) // up to F6
        return 1.0 + (2.0 - 1.0) * (midiNote - 50) / (89.0 - 50.0);
    return 2.0 + (5.0 - 2.0) * (midiNote - 89) / (108.0 - 89.0);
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

        // Symmetric zero-centroid detuning
        double cents = 0.0;
        if (outNumStrings == 2)
            cents = (s == 0) ? -half : +half;
        else if (outNumStrings == 3)
            cents = (s == 0) ? -half : (s == 1) ? 0.0 : +half;

        p.detuneRatio = std::pow (2.0, cents / 1200.0);

        // Bensa-style provisional loss (order-of-magnitude). Not fitted.
        const double f0Approx = 440.0 * std::pow (2.0, (midiNote - 69) / 12.0);
        p.sigma0 = 0.0044 * f0Approx - 0.04;
        if (p.sigma0 < 0.05) p.sigma0 = 0.05;
        p.sigma1 = 1.0e-6 * f0Approx + 1.0e-5;
    }
    return true;
}

} // namespace gpupiano
