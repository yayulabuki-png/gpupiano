#include "physics/Soundboard.h"
#include <algorithm>
#include <cmath>

namespace bpbp1 {

namespace {
constexpr double kPi = 3.14159265358979323846;
}

bool Soundboard::prepare (double sampleRateHz, int numModes)
{
    if (sampleRateHz <= 0.0)
        return false;

    sampleRate_ = sampleRateHz;
    dt_ = 1.0 / sampleRateHz;
    nModes_ = std::clamp (numModes, 1, kMaxModes);

    const double fc = 5.0;
    hpCoeff_ = std::exp (-2.0 * kPi * fc / sampleRateHz);

    const double baseFreqs[] = {
        50.0, 78.0, 95.0, 120.0, 145.0, 170.0,
        210.0, 260.0, 320.0, 400.0, 500.0, 620.0,
        780.0, 950.0, 1150.0, 1400.0, 1700.0, 2100.0,
        2600.0, 3200.0, 4000.0, 5000.0, 6200.0, 7800.0
    };

    for (int i = 0; i < nModes_; ++i)
    {
        auto& m = modes_[static_cast<size_t>(i)];
        m.omega = 2.0 * kPi * baseFreqs[i];
        m.mass  = 0.05 + 0.009 * i; // PROVISIONAL higher mobility
        // lower modes more damped; mid modes ring longer (PROVISIONAL)
        m.sigma = 5.5 + 0.55 * i; // PROVISIONAL: longer board sustain
        m.baseResidue = 1.0 / (1.0 + 0.04 * i);

        // Literature-ish radiation efficiency: weak bass, peak mid, treble roll-off
        const double f = baseFreqs[i];
        if (f < 100.0)
            m.radiationWeight = 0.08 + 0.5 * (f / 100.0);
        else if (f < 800.0)
            m.radiationWeight = 0.58 + 0.42 * ((f - 100.0) / 700.0);
        else if (f < 3000.0)
            m.radiationWeight = 1.0;
        else
            m.radiationWeight = 3000.0 / (f + 500.0);

        m.q = 0.0;
        m.v = 0.0;
    }

    reset();
    return true;
}

void Soundboard::reset()
{
    pendingForce_ = 0.0;
    pendingPos_ = 0.5;
    lastRadiation_ = 0.0;
    lastAbsorbedForce_ = 0.0;
    hpState_ = 0.0;
    for (int i = 0; i < nModes_; ++i)
    {
        modes_[static_cast<size_t>(i)].q = 0.0;
        modes_[static_cast<size_t>(i)].v = 0.0;
    }
}

void Soundboard::addForce (double forceNewtons, double normalizedKeyPosition)
{
    pendingForce_ += forceNewtons;
    pendingPos_ = std::clamp (normalizedKeyPosition, 0.0, 1.0);
}

void Soundboard::renderNextSample()
{
    const double F = pendingForce_;
    const double pos = pendingPos_;
    pendingForce_ = 0.0;
    lastAbsorbedForce_ = F;

    double rad = 0.0;
    for (int i = 0; i < nModes_; ++i)
    {
        auto& m = modes_[static_cast<size_t>(i)];
        // Position-dependent coupling (PROVISIONAL spatial shape family)
        const double spatial = 0.50 + 0.50 * std::sin (kPi * (i + 1) * pos);
        const double residue = m.baseResidue * spatial;
        // symplectic Euler: velocity then position
        const double acc = (F * residue / m.mass)
                         - m.sigma * m.v
                         - m.omega * m.omega * m.q;
        m.v += acc * dt_;
        m.q += m.v * dt_;
        rad += m.v * m.radiationWeight;
    }

    // PROVISIONAL diagnostic scale – NOT calibrated sound pressure
    const double scaled = rad * 12.0;
    const double out = scaled - hpState_;
    hpState_ = hpState_ * hpCoeff_ + scaled * (1.0 - hpCoeff_);
    // Gentle soft-knee (less aggressive than tanh/0.25) — still NOT calibrated SPL
    const double x = out * 0.15;
    lastRadiation_ = x / (1.0 + std::abs (x));
}

double Soundboard::storedEnergy() const noexcept
{
    double E = 0.0;
    for (int i = 0; i < nModes_; ++i)
    {
        const auto& m = modes_[static_cast<size_t>(i)];
        E += 0.5 * m.mass * m.v * m.v;
        E += 0.5 * m.mass * m.omega * m.omega * m.q * m.q;
    }
    return E;
}

double Soundboard::modeFrequencyHz (int i) const noexcept
{
    if (i < 0 || i >= nModes_)
        return 0.0;
    return modes_[static_cast<size_t>(i)].omega / (2.0 * kPi);
}

} // namespace bpbp1
