#include "physics/CoupledPianoCourse.h"

#include <algorithm>
#include <cmath>

namespace gpupiano {

namespace {
constexpr double kPi = 3.14159265358979323846;

double stiffOmega (const StringPhysicalParams& p, int n1Based)
{
    if (p.lengthMetres <= 0.0 || p.linearDensityKgPerM <= 0.0 || p.tensionNewtons <= 0.0)
        return 0.0;
    const double n = static_cast<double> (n1Based);
    const double k = n * kPi / p.lengthMetres;
    const double k2 = k * k;
    const double omegaSq = (p.tensionNewtons / p.linearDensityKgPerM) * k2
                         + (p.bendingStiffnessNm2 / p.linearDensityKgPerM) * k2 * k2;
    return std::sqrt (std::max (0.0, omegaSq)) * p.detuneRatio;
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
    dt_ = 1.0 / sampleRateHz;
    numStrings_ = numStrings;
    hammerParams_ = hammer;

    for (int s = 0; s < numStrings_; ++s)
        strings_[static_cast<size_t>(s)].params = strings[static_cast<size_t>(s)];

    rebuildModes();

    // Simple CFL-inspired substep choice from highest mode frequency
    double maxF = 0.0;
    for (int s = 0; s < numStrings_; ++s)
        for (int m = 0; m < strings_[static_cast<size_t>(s)].numModes; ++m)
            maxF = std::max (maxF, strings_[static_cast<size_t>(s)].modes[static_cast<size_t>(m)].omega / (2.0 * kPi));

    internalSubsteps_ = 1;
    if (maxF > 0.0)
    {
        const double samplesPerCycle = sampleRateHz / maxF;
        if (samplesPerCycle < 6.0)
            internalSubsteps_ = static_cast<int> (std::ceil (6.0 / samplesPerCycle));
        internalSubsteps_ = std::clamp (internalSubsteps_, 1, 16);
    }

    reset();
    return true;
}

void CoupledPianoCourse::rebuildModes()
{
    for (int s = 0; s < numStrings_; ++s)
    {
        auto& st = strings_[static_cast<size_t>(s)];
        const auto& p = st.params;
        st.numModes = 0;

        if (p.lengthMetres <= 0.0 || p.linearDensityKgPerM <= 0.0)
            continue;

        const double modalMass = p.linearDensityKgPerM * p.lengthMetres * 0.5;
        const double xc = hammerParams_.contactPositionRatio * p.lengthMetres;

        for (int n = 1; n <= kMaxModesPerString; ++n)
        {
            const double omega = stiffOmega (p, n);
            if (omega <= 0.0 || omega > kPi * sampleRate_ * 0.9)
                break;

            auto& mode = st.modes[static_cast<size_t>(st.numModes)];
            mode.omega = omega;
            mode.mass  = modalMass;
            mode.q = 0.0;
            mode.v = 0.0;

            // σ(k) ≈ σ0 + σ1 k²   (Bensa-style)
            const double k = n * kPi / p.lengthMetres;
            mode.sigma = p.sigma0 + p.sigma1 * k * k;

            mode.shapeAtContact = std::sin (n * kPi * hammerParams_.contactPositionRatio);
            mode.shapeAtBridge  = std::sin (n * kPi * 0.99); // near bridge end

            ++st.numModes;
        }
    }
}

void CoupledPianoCourse::reset()
{
    hammerPos_ = 0.0;
    hammerVel_ = 0.0;
    feltZ_ = 0.0;
    bridgePos_ = 0.0;
    bridgeVel_ = 0.0;
    lastBridgeDriveForce_ = 0.0;
    lastHammerForce_ = 0.0;
    active_ = false;
    releasing_ = false;

    for (int s = 0; s < numStrings_; ++s)
        for (int m = 0; m < strings_[static_cast<size_t>(s)].numModes; ++m)
        {
            strings_[static_cast<size_t>(s)].modes[static_cast<size_t>(m)].q = 0.0;
            strings_[static_cast<size_t>(s)].modes[static_cast<size_t>(m)].v = 0.0;
        }
}

void CoupledPianoCourse::noteOn (double hammerVelocityMetresPerSecond)
{
    hammerPos_ = 0.0; // just above contact
    hammerVel_ = std::max (0.0, hammerVelocityMetresPerSecond);
    feltZ_ = 0.0;
    active_ = true;
    releasing_ = false;
}

void CoupledPianoCourse::noteOff()
{
    releasing_ = true;
}

double CoupledPianoCourse::computeContactForce (double compression, double compressionRate) const
{
    if (compression <= 0.0)
        return 0.0;

    const double p = hammerParams_.exponentP;
    const double k = hammerParams_.stiffnessK;
    const double alpha = hammerParams_.relaxationTimeSeconds;

    // Rate-dependent power law (PROVISIONAL approximation of hereditary felt)
    const double compPow = std::pow (compression, p);
    const double dCompPow = (compression > 1e-12)
                          ? p * std::pow (compression, p - 1.0) * compressionRate
                          : 0.0;

    double F = k * (compPow + alpha * dCompPow);
    F = std::clamp (F, 0.0, hammerParams_.maxForceNewtons);
    return F;
}

void CoupledPianoCourse::renderNextSample()
{
    if (! active_)
        return;

    const double h = dt_ / static_cast<double> (internalSubsteps_);
    double bridgeForceAcc = 0.0;
    double hammerForceAcc = 0.0;

    for (int step = 0; step < internalSubsteps_; ++step)
    {
        // 1. String displacement at contact point (sum of modal contributions)
        double yContact = 0.0;
        for (int s = 0; s < numStrings_; ++s)
        {
            const auto& st = strings_[static_cast<size_t>(s)];
            for (int m = 0; m < st.numModes; ++m)
            {
                const auto& mode = st.modes[static_cast<size_t>(m)];
                yContact += mode.q * mode.shapeAtContact;
            }
        }
        yContact /= std::max (1, numStrings_); // average for multi-string course

        // 2. Hammer–string contact (unilateral)
        const double compression = hammerPos_ - yContact;
        const double compressionRate = hammerVel_; // approximate
        const double Fcontact = computeContactForce (compression, compressionRate);
        hammerForceAcc += Fcontact;

        // 3. Advance hammer
        const double hammerAcc = -Fcontact / hammerParams_.massKg;
        hammerVel_ += hammerAcc * h;
        hammerPos_ += hammerVel_ * h;

        // 4. Distribute equal-and-opposite force to each string's modes
        const double forcePerString = Fcontact / std::max (1, numStrings_);
        for (int s = 0; s < numStrings_; ++s)
        {
            auto& st = strings_[static_cast<size_t>(s)];
            for (int m = 0; m < st.numModes; ++m)
            {
                auto& mode = st.modes[static_cast<size_t>(m)];
                const double fModal = forcePerString * mode.shapeAtContact;
                const double acc = (fModal / mode.mass) - mode.sigma * mode.v - mode.omega * mode.omega * mode.q;
                mode.v += acc * h;
                mode.q += mode.v * h;
            }
        }

        // 5. Bridge drive from near-end modal forces (PROVISIONAL single oscillator)
        double Fbridge = 0.0;
        for (int s = 0; s < numStrings_; ++s)
        {
            const auto& st = strings_[static_cast<size_t>(s)];
            for (int m = 0; m < st.numModes; ++m)
            {
                const auto& mode = st.modes[static_cast<size_t>(m)];
                // Approximate transverse force contribution
                Fbridge += mode.mass * mode.omega * mode.omega * mode.q * mode.shapeAtBridge * 0.1;
            }
        }
        bridgeForceAcc += Fbridge;

        // Simple bridge oscillator update (PROVISIONAL – not measured admittance)
        const double bridgeAcc = (Fbridge / bridgeMass_)
                               - bridgeSigma_ * bridgeVel_
                               - bridgeOmega_ * bridgeOmega_ * bridgePos_;
        bridgeVel_ += bridgeAcc * h;
        bridgePos_ += bridgeVel_ * h;

        // Release damping proxy
        if (releasing_)
        {
            for (int s = 0; s < numStrings_; ++s)
            {
                auto& st = strings_[static_cast<size_t>(s)];
                for (int m = 0; m < st.numModes; ++m)
                    st.modes[static_cast<size_t>(m)].v *= (1.0 - 15.0 * h); // strong extra damping
            }
        }
    }

    lastHammerForce_ = hammerForceAcc / static_cast<double> (internalSubsteps_);
    lastBridgeDriveForce_ = bridgeForceAcc / static_cast<double> (internalSubsteps_);

    // Deactivate when almost silent after release
    if (releasing_ && storedEnergyJoules() < 1e-12)
        active_ = false;
}

int CoupledPianoCourse::numModes (int stringIndex) const noexcept
{
    if (stringIndex < 0 || stringIndex >= numStrings_)
        return 0;
    return strings_[static_cast<size_t>(stringIndex)].numModes;
}

double CoupledPianoCourse::modalFrequencyHz (int stringIndex, int modeIndex) const noexcept
{
    if (stringIndex < 0 || stringIndex >= numStrings_)
        return 0.0;
    const auto& st = strings_[static_cast<size_t>(stringIndex)];
    if (modeIndex < 0 || modeIndex >= st.numModes)
        return 0.0;
    return st.modes[static_cast<size_t>(modeIndex)].omega / (2.0 * kPi);
}

double CoupledPianoCourse::storedEnergyJoules() const noexcept
{
    double E = 0.5 * hammerParams_.massKg * hammerVel_ * hammerVel_;
    E += 0.5 * bridgeMass_ * bridgeVel_ * bridgeVel_;
    E += 0.5 * bridgeMass_ * bridgeOmega_ * bridgeOmega_ * bridgePos_ * bridgePos_;

    for (int s = 0; s < numStrings_; ++s)
    {
        const auto& st = strings_[static_cast<size_t>(s)];
        for (int m = 0; m < st.numModes; ++m)
        {
            const auto& mode = st.modes[static_cast<size_t>(m)];
            E += 0.5 * mode.mass * mode.v * mode.v;
            E += 0.5 * mode.mass * mode.omega * mode.omega * mode.q * mode.q;
        }
    }
    return E;
}

} // namespace gpupiano
