#include "physics/CoupledPianoCourse.h"

#include <algorithm>
#include <cmath>

namespace gpupiano {

namespace {

/** Stiff-string dispersion relation for mode n (1-based). */
double stiffStringFrequencyHz (const StringPhysicalParams& p, int modeIndex1Based)
{
    if (p.lengthMetres <= 0.0 || p.linearDensityKgPerM <= 0.0 || p.tensionNewtons <= 0.0)
        return 0.0;

    const double n = static_cast<double> (modeIndex1Based);
    const double k = n * 3.14159265358979323846 / p.lengthMetres; // wave number
    const double T = p.tensionNewtons;
    const double mu = p.linearDensityKgPerM;
    const double EI = p.bendingStiffnessNm2;

    // ω² = (T/µ) k² + (EI/µ) k⁴
    const double omegaSq = (T / mu) * k * k + (EI / mu) * k * k * k * k;
    const double f = std::sqrt (std::max (0.0, omegaSq)) / (2.0 * 3.14159265358979323846);
    return f * p.detuneRatio;
}

} // namespace

bool CoupledPianoCourse::prepare (double sampleRateHz,
                                  const std::array<StringPhysicalParams, kMaxStrings>& strings,
                                  int numStrings,
                                  const HammerFeltParams& hammer)
{
    if (sampleRateHz <= 0.0 || numStrings < 1 || numStrings > kMaxStrings)
        return false;

    sampleRate_ = sampleRateHz;
    numStrings_ = numStrings;
    stringParams_ = strings;
    hammerParams_ = hammer;

    // Placeholder: choose a conservative internal substep count.
    // Real implementation will compute CFL / highest modal frequency.
    internalSubsteps_ = 1;

    reset();
    return true;
}

void CoupledPianoCourse::reset()
{
    lastBridgeDriveForce_ = 0.0;
    lastHammerForce_ = 0.0;
    active_ = false;
    releasing_ = false;
    // TODO: zero all modal states and hammer state
}

void CoupledPianoCourse::noteOn (double hammerVelocityMetresPerSecond)
{
    // TODO: set hammer velocity, engage contact
    (void) hammerVelocityMetresPerSecond;
    active_ = true;
    releasing_ = false;
}

void CoupledPianoCourse::noteOff()
{
    releasing_ = true;
    // TODO: enable release damping proxy
}

void CoupledPianoCourse::renderNextSample()
{
    if (! active_)
        return;

    // TODO: substepped velocity-Verlet (or energy-consistent scheme)
    //       - advance hammer / felt contact (unilateral)
    //       - advance string modal states with bridge coupling
    //       - accumulate bridge drive force
    //       - update energy diagnostics

    lastHammerForce_ = 0.0;
    lastBridgeDriveForce_ = 0.0;
}

int CoupledPianoCourse::numModes (int stringIndex) const noexcept
{
    if (stringIndex < 0 || stringIndex >= numStrings_)
        return 0;
    return kMaxModesPerString; // placeholder
}

double CoupledPianoCourse::modalFrequencyHz (int stringIndex, int modeIndex) const noexcept
{
    if (stringIndex < 0 || stringIndex >= numStrings_)
        return 0.0;
    if (modeIndex < 0 || modeIndex >= kMaxModesPerString)
        return 0.0;

    return stiffStringFrequencyHz (stringParams_[static_cast<size_t> (stringIndex)], modeIndex + 1);
}

double CoupledPianoCourse::storedEnergyJoules() const noexcept
{
    // TODO: sum kinetic + potential of hammer, strings, bridge, felt
    return 0.0;
}

} // namespace gpupiano
