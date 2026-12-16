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

    // PROVISIONAL isotropic rectangular-plate-like frequencies (not measured).
    // Ordered roughly ascending; loss factors loosely from Suzuki-style priors.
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
        m.mass  = 0.4 + 0.05 * i;          // PROVISIONAL
        m.sigma = (i == 0) ? 20.0 : 8.0;   // rough loss
        m.baseResidue = 1.0 / (1.0 + 0.08 * i);
        // Crude radiation: favor mid modes, suppress very low / very high
        const double f = baseFreqs[i];
        m.radiationWeight = (f < 80.0) ? 0.05 : (f > 3000.0 ? 0.3 : 1.0);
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

    // Crude position-dependent residue: lower modes stronger near bass end,
    // higher modes somewhat more even. PROVISIONAL, not measured mode shapes.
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
    lastRadiation_ = rad * 0.001; // arbitrary scale – NOT Pa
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
