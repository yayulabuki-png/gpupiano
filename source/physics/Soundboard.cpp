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

    // PROVISIONAL board modal set (not measured piano plate eigenvalues)
    const double baseFreqs[] = {
        48.0, 72.0, 95.0, 118.0, 145.0, 175.0,
        210.0, 255.0, 310.0, 380.0, 460.0, 560.0,
        680.0, 820.0, 1000.0, 1220.0, 1480.0, 1800.0,
        2200.0, 2700.0, 3300.0, 4100.0, 5200.0, 6500.0
    };

    for (int i = 0; i < nModes_; ++i)
    {
        auto& m = modes_[static_cast<size_t>(i)];
        m.omega = 2.0 * kPi * baseFreqs[i];
        // Lower modes: larger modal mass (board bulk); HF: lighter
        m.mass  = 0.08 / (1.0 + 0.12 * i) + 0.012;
        // Bass board modes damped more; mid rings longer (PROVISIONAL)
        m.sigma = 3.5 + 0.35 * i + (i < 3 ? 2.0 : 0.0);
        m.baseResidue = 1.0 / (1.0 + 0.035 * i);

        // Literature-ish radiation efficiency: weak bass, peak mid, treble roll-off
        const double f = baseFreqs[i];
        if (f < 100.0)
            m.radiationWeight = 0.10 + 0.55 * (f / 100.0);
        else if (f < 900.0)
            m.radiationWeight = 0.65 + 0.40 * ((f - 100.0) / 800.0);
        else if (f < 2800.0)
            m.radiationWeight = 1.05;
        else
            m.radiationWeight = 2800.0 / (f + 400.0);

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
    pendingPosWeight_ = 0.0;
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
    // Force-magnitude weighted key position (chords: not last-writer-wins)
    const double w = std::abs (forceNewtons);
    const double pos = std::clamp (normalizedKeyPosition, 0.0, 1.0);
    pendingPos_ = (pendingPosWeight_ * pendingPos_ + w * pos)
                / std::max (1e-18, pendingPosWeight_ + w);
    pendingPosWeight_ += w;
}

void Soundboard::renderNextSample()
{
    const double F = pendingForce_;
    const double pos = pendingPos_;
    pendingForce_ = 0.0;
    pendingPosWeight_ = 0.0;
    lastAbsorbedForce_ = F;

    double rad = 0.0;
    for (int i = 0; i < nModes_; ++i)
    {
        auto& m = modes_[static_cast<size_t>(i)];
        // Position-dependent coupling: 1st + 2nd spatial family (PROVISIONAL plate-ish)
        const double s1 = std::sin (kPi * (i + 1) * pos);
        const double s2 = std::sin (2.0 * kPi * (i + 1) * 0.5 * pos);
        const double spatial = 0.55 + 0.35 * s1 + 0.10 * s2;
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
    const double scaled = rad * 14.0;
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
