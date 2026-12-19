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

// PROVISIONAL mensura: ideal flexible-string f0 ≈ equal temperament.
// Stiffness will raise actual modal f1 slightly. Not a measured scale.
double etHz (int midi)
{
    return 440.0 * std::pow (2.0, (midi - 69) / 12.0);
}
} // namespace

const std::array<ScaleEntry, PianoScale::kNumKeys> PianoScale::table_ = [] {
    std::array<ScaleEntry, kNumKeys> t {};

    for (int i = 0; i < kNumKeys; ++i)
    {
        const int midi = kLowestMidi + i;
        const double f = etHz (midi);
        const double u = (midi - kLowestMidi) / static_cast<double> (kHighestMidi - kLowestMidi);

        double L = 0.0;
        if (midi < 40)
            L = 2.05 - 0.025 * (midi - 21);
        else if (midi < 60)
            L = 1.55 - 0.035 * (midi - 40);
        else if (midi < 80)
            L = 0.85 - 0.025 * (midi - 60);
        else
            L = 0.35 - 0.010 * (midi - 80);
        if (L < 0.05) L = 0.05;

        int nStr = 3;
        if (midi < 33) nStr = 1;
        else if (midi < 45) nStr = 2;

        double T = 1500.0 - 700.0 * u;
        if (T < 600.0) T = 600.0;
        if (T > 1600.0) T = 1600.0;

        double mu = T / ((2.0 * L * f) * (2.0 * L * f));
        if (mu > 0.05) mu = 0.05;
        if (mu < 0.0003) mu = 0.0003;
        T = mu * (2.0 * L * f) * (2.0 * L * f);
        if (T < 500.0) T = 500.0;
        if (T > 1800.0) T = 1800.0;
        mu = T / ((2.0 * L * f) * (2.0 * L * f));

        // Plain-wire equivalent core diameter (PROVISIONAL)
        const double r = std::sqrt (mu / (7800.0 * 3.14159265358979323846));
        double dCore = 2.0 * r * (midi > 50 ? 0.6 : 0.9);
        if (dCore < 0.00035) dCore = 0.00035;
        if (dCore > 0.0025) dCore = 0.0025;

        t[static_cast<size_t> (i)] = make (midi, nStr, L, T, mu, dCore);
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
    // PROVISIONAL: mid chorusing a bit richer; treble still wider
    if (midiNote <= 45) return 0.9;
    if (midiNote <= 72)
        return 0.9 + 1.6 * (midiNote - 45) / (72.0 - 45.0); // ~0.9 .. 2.5
    if (midiNote <= 96)
        return 2.5 + 1.5 * (midiNote - 72) / (96.0 - 72.0); // ~2.5 .. 4.0
    return 4.0 + 2.0 * (midiNote - 96) / (108.0 - 96.0);   // ~4.0 .. 6.0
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
        // Effective EI: bare steel core underestimates piano inharmonicity (wound, tension geometry).
        // PROVISIONAL scale factor for audible partial stretch (Gate A B2/B3).
        constexpr double kInharmEIScale = 40.0;
        p.bendingStiffnessNm2 = kInharmEIScale * kSteelYoungModulus
                              * 3.14159265358979323846 * r * r * r * r / 4.0;

        // Retune tension so stiff-string f1 matches ET target (PROVISIONAL)
        {
            constexpr double kPi = 3.14159265358979323846;
            const double fTarget = 440.0 * std::pow (2.0, (midiNote - 69) / 12.0);
            const double k1 = kPi / p.lengthMetres;
            const double omega1 = 2.0 * kPi * fTarget;
            const double Tadj = p.linearDensityKgPerM * (omega1 * omega1) / (k1 * k1)
                              - p.bendingStiffnessNm2 * k1 * k1;
            if (Tadj > 200.0)
                p.tensionNewtons = Tadj;
        }

        double cents = 0.0;
        if (outNumStrings == 2)
            cents = (s == 0) ? -half : +half;
        else if (outNumStrings == 3)
            cents = (s == 0) ? -half : (s == 1) ? 0.0 : +half;

        p.detuneRatio = std::pow (2.0, cents / 1200.0);

        const double f0Approx = 440.0 * std::pow (2.0, (midiNote - 69) / 12.0);
        // PROVISIONAL frequency-dependent loss (higher modes die faster)
        // Bass: longer ring; treble: quicker decay
        p.sigma0 = 0.0012 * f0Approx + 0.015;
        if (p.sigma0 < 0.025) p.sigma0 = 0.025;
        if (p.sigma0 > 3.2) p.sigma0 = 3.2;
        p.sigma1 = 1.5e-6 * f0Approx + 1.2e-5;
    }
    return true;
}

void PianoScale::fillHammerParams (int midiNote, HammerFeltParams& out) noexcept
{
    // Start from structural defaults, then scale by register.
    out = HammerFeltParams {};
    out.massKg = hammerMassKg (midiNote);
    out.contactPositionRatio = contactPositionRatio (midiNote);

    // t: 0 = A0, 1 = C8
    const double t = (midiNote - kLowestMidi)
                   / static_cast<double> (kHighestMidi - kLowestMidi);

    // PROVISIONAL: treble slightly softer f0 + lower force ceiling for stability
    // (hard treble felt can be revisited once contact integrator is tighter)
    out.f0Newtons = 7.0e12 * (1.0 - 0.25 * t);   // ~7.0e12 .. ~5.25e12
    out.exponentP = 2.30 - 0.08 * t;             // ~2.30 .. ~2.22
    out.epsilon   = 0.70;
    out.tauSeconds = 1.2e-5;
    out.tauUnloadSeconds = 3.6e-5; // ~3x load tau → hysteresis
    out.maxForceNewtons = 5000.0 * (1.0 - 0.35 * t); // ~5 kN .. ~3.25 kN
    out.enableFeltDissipation = true;
}

} // namespace bpbp1
