#include "physics/Soundboard.h"
#include <algorithm>

namespace gpupiano {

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

    // ~5 Hz high-pass for numerical DC only (not musical EQ)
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
        m.mass  = 0.4 + 0.05 * i;
        m.sigma = (i == 0) ? 20.0 : 8.0;
        m.baseResidue = 1.0 / (1.0 + 0.08 * i);

        const double f = baseFreqs[i];
        if (f < 80.0)
            m.radiationWeight = 0.04 + 0.3 * (f / 80.0);
        else if (f < 1500.0)
            m.radiationWeight = 0.7 + 0.3 * ((f - 80.0) / 1420.0);
        else
            m.radiationWeight = 1.0 * (3000.0 / (f + 1500.0));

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

    double rad = 0.0;
    for (int i = 0; i < nModes_; ++i)
    {
        auto& m = modes_[static_cast<size_t>(i)];
        const double spatial = 0.6 + 0.4 * std::sin (kPi * (i + 1) * pos);
        const double residue = m.baseResidue * spatial;
        const double acc = (F * residue / m.mass)
                         - m.sigma * m.v
                         - m.omega * m.omega * m.q;
        m.v += acc * dt_;
        m.q += m.v * dt_;
        rad += m.v * m.radiationWeight;
    }

    const double scaled = rad * 0.001;
    // One-pole DC block: y[n] = x[n] - x[n-1] + coeff * y[n-1]
    // Implemented as: out = scaled - hpState_; hpState_ = scaled - (1-coeff)*out ... simpler form:
    const double out = scaled - hpState_;
    hpState_ = hpState_ * hpCoeff_ + scaled * (1.0 - hpCoeff_);
    lastRadiation_ = out;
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

} // namespace gpupiano
