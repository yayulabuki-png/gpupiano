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

    double maxF = 0.0;
    for (int s = 0; s < numStrings_; ++s)
        for (int m = 0; m < strings_[static_cast<size_t>(s)].numModes; ++m)
            maxF = std::max (maxF, strings_[static_cast<size_t>(s)].modes[static_cast<size_t>(m)].omega / (2.0 * kPi));

    internalSubsteps_ = 1;
    if (maxF > 0.0)
    {
        const double samplesPerCycle = sampleRateHz / maxF;
        if (samplesPerCycle < 8.0)
            internalSubsteps_ = static_cast<int> (std::ceil (8.0 / samplesPerCycle));
        internalSubsteps_ = std::clamp (internalSubsteps_, 1, 24);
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

            const double k = n * kPi / p.lengthMetres;
            mode.sigma = p.sigma0 + p.sigma1 * k * k;
            if (! hammerParams_.enableFeltDissipation)
                mode.sigma = 0.0; // lossless string modes for energy tests

            mode.shapeAtContact = std::sin (n * kPi * hammerParams_.contactPositionRatio);
            mode.shapeAtBridge  = std::sin (n * kPi * 0.99);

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
    peakHammerForce_ = 0.0;
    contactSamples_ = 0;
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
    hammerPos_ = 0.0;
    hammerVel_ = std::max (0.0, hammerVelocityMetresPerSecond);
    feltZ_ = 0.0;
    peakHammerForce_ = 0.0;
    contactSamples_ = 0;
    active_ = true;
    releasing_ = false;
}

void CoupledPianoCourse::noteOff()
{
    releasing_ = true;
}

double CoupledPianoCourse::computeContactForce (double compression, double h)
{
    if (compression <= 0.0)
    {
        feltZ_ *= std::exp (-h / std::max (1e-12, hammerParams_.tauSeconds)); // relax toward 0
        return 0.0;
    }

    const double p = hammerParams_.exponentP;
    const double uPow = std::pow (compression, p);

    // Exact exponential update for constant u^p over the step (first-order hold)
    const double tau = std::max (1e-12, hammerParams_.tauSeconds);
    const double a = std::exp (-h / tau);
    feltZ_ = a * feltZ_ + (1.0 - a) * uPow;

    double F;
    if (hammerParams_.enableFeltDissipation)
        F = hammerParams_.f0Newtons * (uPow - hammerParams_.epsilon * feltZ_);
    else
        F = hammerParams_.f0Newtons * uPow; // conservative elastic for energy tests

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
    bool anyContact = false;

    for (int step = 0; step < internalSubsteps_; ++step)
    {
        double yContact = 0.0;
        for (int s = 0; s < numStrings_; ++s)
        {
            const auto& st = strings_[static_cast<size_t>(s)];
            for (int m = 0; m < st.numModes; ++m)
                yContact += st.modes[static_cast<size_t>(m)].q * st.modes[static_cast<size_t>(m)].shapeAtContact;
        }
        yContact /= std::max (1, numStrings_);

        const double compression = hammerPos_ - yContact;
        const double Fcontact = computeContactForce (compression, h);
        hammerForceAcc += Fcontact;
        if (Fcontact > 0.0)
            anyContact = true;
        peakHammerForce_ = std::max (peakHammerForce_, Fcontact);

        // Hammer
        const double hammerAcc = -Fcontact / hammerParams_.massKg;
        hammerVel_ += hammerAcc * h;
        hammerPos_ += hammerVel_ * h;

        // Strings – equal-and-opposite modal force
        const double forcePerString = Fcontact / std::max (1, numStrings_);
        for (int s = 0; s < numStrings_; ++s)
        {
            auto& st = strings_[static_cast<size_t>(s)];
            for (int m = 0; m < st.numModes; ++m)
            {
                auto& mode = st.modes[static_cast<size_t>(m)];
                const double fModal = forcePerString * mode.shapeAtContact;
                // Semi-implicit style: damping and stiffness on current state
                const double acc = (fModal / mode.mass) - mode.sigma * mode.v - mode.omega * mode.omega * mode.q;
                mode.v += acc * h;
                mode.q += mode.v * h;
            }
        }

        // Bridge drive (PROVISIONAL single oscillator)
        double Fbridge = 0.0;
        for (int s = 0; s < numStrings_; ++s)
        {
            const auto& st = strings_[static_cast<size_t>(s)];
            for (int m = 0; m < st.numModes; ++m)
            {
                const auto& mode = st.modes[static_cast<size_t>(m)];
                Fbridge += mode.mass * mode.omega * mode.omega * mode.q * mode.shapeAtBridge * 0.08;
            }
        }
        bridgeForceAcc += Fbridge;

        const double bSigma = hammerParams_.enableFeltDissipation ? bridgeSigma_ : 0.0;
        const double bridgeAcc = (Fbridge / bridgeMass_)
                               - bSigma * bridgeVel_
                               - bridgeOmega_ * bridgeOmega_ * bridgePos_;
        bridgeVel_ += bridgeAcc * h;
        bridgePos_ += bridgeVel_ * h;

        if (releasing_)
        {
            for (int s = 0; s < numStrings_; ++s)
            {
                auto& st = strings_[static_cast<size_t>(s)];
                for (int m = 0; m < st.numModes; ++m)
                    st.modes[static_cast<size_t>(m)].v *= (1.0 - 12.0 * h);
            }
        }
    }

    lastHammerForce_ = hammerForceAcc / static_cast<double> (internalSubsteps_);
    lastBridgeDriveForce_ = bridgeForceAcc / static_cast<double> (internalSubsteps_);
    if (anyContact)
        ++contactSamples_;

    if (releasing_ && storedEnergyJoules() < 1e-13)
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
