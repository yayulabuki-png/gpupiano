#include "physics/CoupledPianoCourse.h"
#include "physics/Soundboard.h"

#include <algorithm>
#include <cmath>

namespace bpbp1 {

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

    // Register-ish bridge mobility from mean string length (PROVISIONAL)
    {
        double meanL = 0.0;
        for (int s = 0; s < numStrings_; ++s)
            meanL += strings_[static_cast<size_t>(s)].params.lengthMetres;
        meanL /= std::max (1, numStrings_);
        // Long bass strings → heavier/slower bridge; short treble → lighter/faster
        const double t = std::clamp ((0.9 - meanL) / 0.85, 0.0, 1.0);
        bridgeMass_  = 0.055 - 0.030 * t;          // ~0.055 .. 0.025 kg
        bridgeOmega_ = 2.0 * kPi * (55.0 + 90.0 * t); // ~55 .. 145 Hz
        bridgeSigma_ = 2.0 + 1.5 * t;
    }

    double maxF = 0.0;
    for (int s = 0; s < numStrings_; ++s)
        for (int m = 0; m < strings_[static_cast<size_t>(s)].numModes; ++m)
            maxF = std::max (maxF, strings_[static_cast<size_t>(s)].modes[static_cast<size_t>(m)].omega / (2.0 * kPi));

    internalSubsteps_ = 1;
    if (maxF > 0.0)
    {
        const double samplesPerCycle = sampleRateHz / maxF;
        if (samplesPerCycle < 10.0)
            internalSubsteps_ = static_cast<int> (std::ceil (10.0 / samplesPerCycle));
        // Contact needs fine substeps even when Nyquist is comfortable
        internalSubsteps_ = std::max (internalSubsteps_, 4);
        // Short / treble strings: finer contact grid (use f1, not max mode)
        double f1 = 0.0;
        double minL = 1e9;
        for (int s = 0; s < numStrings_; ++s)
        {
            if (strings_[static_cast<size_t>(s)].numModes > 0)
                f1 = std::max (f1, strings_[static_cast<size_t>(s)].modes[0].omega / (2.0 * kPi));
            minL = std::min (minL, strings_[static_cast<size_t>(s)].params.lengthMetres);
        }
        if (f1 > 1000.0 || minL < 0.25)
            internalSubsteps_ = std::max (internalSubsteps_, 10);
        if (f1 > 2000.0 || minL < 0.12)
            internalSubsteps_ = std::max (internalSubsteps_, 16);
        internalSubsteps_ = std::clamp (internalSubsteps_, 1, 32);
    }

    reset();
    return true;
}

void CoupledPianoCourse::attachSoundboard (Soundboard* board, double normalizedKeyPosition)
{
    board_ = board;
    keyPosition_ = std::clamp (normalizedKeyPosition, 0.0, 1.0);
}

void CoupledPianoCourse::setHammerParams (const HammerFeltParams& hammer) noexcept
{
    // Update felt/mass without modal rebuild (contact shape uses stored ratio from prepare)
    hammerParams_.massKg = hammer.massKg;
    hammerParams_.f0Newtons = hammer.f0Newtons;
    hammerParams_.exponentP = hammer.exponentP;
    hammerParams_.epsilon = hammer.epsilon;
    hammerParams_.tauSeconds = hammer.tauSeconds;
    hammerParams_.tauUnloadSeconds = hammer.tauUnloadSeconds;
    hammerParams_.maxForceNewtons = hammer.maxForceNewtons;
    hammerParams_.enableFeltDissipation = hammer.enableFeltDissipation;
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

        const double L = p.lengthMetres;
        const double mu = p.linearDensityKgPerM;
        const double modalMass = mu * L * 0.5;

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
            const double k = n * kPi / L;
            mode.sigma = p.sigma0 + p.sigma1 * k * k;
            // Extra HF loss helps treble contact remain bounded (PROVISIONAL)
            if (omega > 2.0 * kPi * 2000.0)
                mode.sigma += 0.15 * (omega / (2.0 * kPi * 1000.0));
            if (! hammerParams_.enableFeltDissipation)
                mode.sigma = 0.0;
            mode.shapeAtContact = std::sin (n * kPi * hammerParams_.contactPositionRatio);
            mode.slopeAtBridge = (n * kPi / L) * ((n % 2 == 0) ? 1.0 : -1.0);
            mode.crossBridge = mu * L * ((n % 2 == 1) ? 1.0 : -1.0) / (n * kPi);
            ++st.numModes;
        }
    }
}

void CoupledPianoCourse::reset()
{
    hammerPos_ = 0.0;
    hammerVel_ = 0.0;
    feltZ_ = 0.0;
    prevCompression_ = 0.0;
    bridgePos_ = 0.0;
    bridgeVel_ = 0.0;
    lastBridgeDriveForce_ = 0.0;
    lastHammerForce_ = 0.0;
    peakHammerForce_ = 0.0;
    lastStringRad_ = 0.0;
    contactRatioOverride_ = -1.0;
    contactSamples_ = 0;
    active_ = false;
    releasing_ = false;
    damperAmount_ = 0.0;
    damperTarget_ = 1.0;
    cumBridgeWork_ = 0.0;
    cumHammerWork_ = 0.0;
    peakEnergy_ = 0.0;
    prevBridgePos_ = 0.0;
    prevHammerPos_ = 0.0;
    for (int s = 0; s < numStrings_; ++s)
        for (int m = 0; m < strings_[static_cast<size_t>(s)].numModes; ++m)
        {
            strings_[static_cast<size_t>(s)].modes[static_cast<size_t>(m)].q = 0.0;
            strings_[static_cast<size_t>(s)].modes[static_cast<size_t>(m)].v = 0.0;
        }
}

void CoupledPianoCourse::noteOn (double hammerVelocityMetresPerSecond)
{
    // Small approach gap (string at rest ~0); positive direction into string
    hammerPos_ = -2.0e-4;
    hammerVel_ = std::max (0.0, hammerVelocityMetresPerSecond);
    // PROVISIONAL: louder strikes shift contact slightly toward bridge
    {
        const double u = std::clamp (hammerVel_ / 4.0, 0.0, 1.0);
        const double base = hammerParams_.contactPositionRatio;
        contactRatioOverride_ = base + 0.025 * u * u;
        for (int s = 0; s < numStrings_; ++s)
        {
            auto& st = strings_[static_cast<size_t>(s)];
            for (int m = 0; m < st.numModes; ++m)
            {
                const int n = m + 1;
                st.modes[static_cast<size_t>(m)].shapeAtContact =
                    std::sin (n * 3.14159265358979323846 * contactRatioOverride_);
            }
        }
    }
    feltZ_ = 0.0;
    prevCompression_ = 0.0;
    peakHammerForce_ = 0.0;
    contactSamples_ = 0;
    active_ = true;
    releasing_ = false;
    damperAmount_ = 0.0;
    damperTarget_ = 1.0;
    cumBridgeWork_ = 0.0;
    cumHammerWork_ = 0.0;
    peakEnergy_ = 0.0;
    prevBridgePos_ = bridgePos_;
    prevHammerPos_ = hammerPos_;
}

void CoupledPianoCourse::noteOff()
{
    releasing_ = true;
    damperTarget_ = 1.0;
}

void CoupledPianoCourse::noteOffWithDamper (double amount01)
{
    releasing_ = true;
    damperTarget_ = std::clamp (amount01, 0.0, 1.0);
}

void CoupledPianoCourse::setDamperTarget (double amount01) noexcept
{
    if (releasing_)
        damperTarget_ = std::clamp (amount01, 0.0, 1.0);
}

double CoupledPianoCourse::computeContactForce (double compression, double h)
{
    if (compression <= 0.0)
    {
        // Relax hereditary state with unload time constant
        const double tauOff = std::max (1e-12, hammerParams_.tauUnloadSeconds);
        feltZ_ *= std::exp (-h / tauOff);
        prevCompression_ = 0.0;
        return 0.0;
    }

    const double p = hammerParams_.exponentP;
    const double uPow = std::pow (compression, p);
    // Asymmetric memory: slower unload → hysteresis loop area (Stulov-ish, PROVISIONAL)
    const bool unloading = compression < prevCompression_;
    const double tau = std::max (1e-12,
        unloading ? hammerParams_.tauUnloadSeconds : hammerParams_.tauSeconds);
    const double a = std::exp (-h / tau);
    feltZ_ = a * feltZ_ + (1.0 - a) * uPow;
    prevCompression_ = compression;

    double F = hammerParams_.enableFeltDissipation
             ? hammerParams_.f0Newtons * (uPow - hammerParams_.epsilon * feltZ_)
             : hammerParams_.f0Newtons * uPow;

    if (F < 0.0)
        F = 0.0;
    // Soft knee into maxForce (avoids hard clip chatter on short treble strings)
    const double Fmax = hammerParams_.maxForceNewtons;
    if (Fmax > 0.0 && F > 0.5 * Fmax)
    {
        const double x = (F - 0.5 * Fmax) / (0.5 * Fmax);
        F = 0.5 * Fmax + 0.5 * Fmax * (x / (1.0 + x));
    }
    return std::min (F, Fmax);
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
        const double xcRatio = (contactRatioOverride_ > 0.0)
            ? contactRatioOverride_
            : hammerParams_.contactPositionRatio;
        // Moving-bridge termination + average modal displacement of the course
        double yModal = 0.0;
        for (int s = 0; s < numStrings_; ++s)
        {
            const auto& st = strings_[static_cast<size_t>(s)];
            double ys = 0.0;
            for (int m = 0; m < st.numModes; ++m)
                ys += st.modes[static_cast<size_t>(m)].q
                    * st.modes[static_cast<size_t>(m)].shapeAtContact;
            yModal += ys;
        }
        yModal /= std::max (1, numStrings_);
        const double yContact = bridgePos_ * xcRatio + yModal;

        const double compression = hammerPos_ - yContact;
        const double Fcontact = computeContactForce (compression, h);
        hammerForceAcc += Fcontact;
        if (Fcontact > 0.0) anyContact = true;
        peakHammerForce_ = std::max (peakHammerForce_, Fcontact);

        const double forcePerString = Fcontact / std::max (1, numStrings_);

        double Fbridge = 0.0;
        for (int s = 0; s < numStrings_; ++s)
        {
            const auto& st = strings_[static_cast<size_t>(s)];
            const auto& p = st.params;
            const double L = p.lengthMetres;
            if (L <= 1e-9) continue;

            double slope = bridgePos_ / L;
            for (int m = 0; m < st.numModes; ++m)
                slope += st.modes[static_cast<size_t>(m)].q
                       * st.modes[static_cast<size_t>(m)].slopeAtBridge;

            Fbridge += p.tensionNewtons * slope;
        }
        bridgeForceAcc += Fbridge;

        hammerVel_ += (-Fcontact / hammerParams_.massKg) * h;

        for (int s = 0; s < numStrings_; ++s)
        {
            auto& st = strings_[static_cast<size_t>(s)];
            for (int m = 0; m < st.numModes; ++m)
            {
                auto& mode = st.modes[static_cast<size_t>(m)];
                // Contact projection + weak passive reaction from bridge slope term
                const double fModal = forcePerString * mode.shapeAtContact
                                    - mode.slopeAtBridge * st.params.tensionNewtons * bridgePos_
                                      * (1.0 / std::max (1e-9, st.params.lengthMetres)) * 0.05;
                const double acc = fModal / mode.mass
                                 - mode.sigma * mode.v
                                 - mode.omega * mode.omega * mode.q;
                mode.v += acc * h;
            }
        }

        const double bSigma = hammerParams_.enableFeltDissipation ? bridgeSigma_ : 0.0;
        double meff = bridgeMass_;
        for (int s = 0; s < numStrings_; ++s)
        {
            const auto& p = strings_[static_cast<size_t>(s)].params;
            meff += p.linearDensityKgPerM * p.lengthMetres / 3.0;
        }
        // Weak two-way coupling: board reaction opposes bridge drive (PROVISIONAL)
        // Disabled in conservative (lossless) mode for Gate C energy probes
        double Freact = 0.0;
        if (board_ != nullptr && hammerParams_.enableFeltDissipation)
            Freact = (0.15 + 0.12 * keyPosition_) * board_->lastAbsorbedForce();
        const double bridgeAcc = ((Fbridge - Freact) / meff)
                               - bSigma * bridgeVel_
                               - bridgeOmega_ * bridgeOmega_ * bridgePos_;
        bridgeVel_ += bridgeAcc * h;

        hammerPos_ += hammerVel_ * h;
        bridgePos_ += bridgeVel_ * h;
        for (int s = 0; s < numStrings_; ++s)
        {
            auto& st = strings_[static_cast<size_t>(s)];
            for (int m = 0; m < st.numModes; ++m)
                st.modes[static_cast<size_t>(m)].q += st.modes[static_cast<size_t>(m)].v * h;
        }

        // Damper felt: ramp toward target over ~8 ms (half-pedal uses target < 1)
        if (releasing_)
        {
            if (damperAmount_ < damperTarget_)
                damperAmount_ = std::min (damperTarget_, damperAmount_ + h / 0.008);
            else
                damperAmount_ = std::max (damperTarget_, damperAmount_ - h / 0.008);
        }
        else
            damperAmount_ = std::max (0.0, damperAmount_ - h / 0.003);

        if (damperAmount_ > 1e-6)
        {
            for (int s = 0; s < numStrings_; ++s)
            {
                auto& st = strings_[static_cast<size_t>(s)];
                for (int m = 0; m < st.numModes; ++m)
                {
                    auto& mode = st.modes[static_cast<size_t>(m)];
                    // Higher partials damped faster (felt contact geometry, PROVISIONAL)
                    const double extra = (4.0 + 0.003 * mode.omega) * damperAmount_;
                    mode.v *= std::exp (-extra * h);
                }
            }
        }
    }

    lastHammerForce_ = hammerForceAcc / static_cast<double> (internalSubsteps_);
    lastBridgeDriveForce_ = bridgeForceAcc / static_cast<double> (internalSubsteps_);
    if (anyContact) ++contactSamples_;

    // PROVISIONAL attack radiation: contact-region transverse velocity (not calibrated SPL)
    {
        double rad = 0.0;
        for (int s = 0; s < numStrings_; ++s)
        {
            const auto& st = strings_[static_cast<size_t>(s)];
            for (int m = 0; m < st.numModes; ++m)
            {
                const auto& mode = st.modes[static_cast<size_t>(m)];
                rad += mode.v * mode.shapeAtContact;
            }
        }
        lastStringRad_ = rad / std::max (1, numStrings_);
    }

    const double db = bridgePos_ - prevBridgePos_;
    cumBridgeWork_ += lastBridgeDriveForce_ * db;
    prevBridgePos_ = bridgePos_;

    // Hammer mechanical work into the course (Gate C diagnostic)
    const double dh = hammerPos_ - prevHammerPos_;
    cumHammerWork_ += lastHammerForce_ * dh;
    prevHammerPos_ = hammerPos_;

    peakEnergy_ = std::max (peakEnergy_, storedEnergyJoules());

    if (board_ != nullptr && hammerParams_.enableFeltDissipation)
        board_->addForce (lastBridgeDriveForce_, keyPosition_);

    // Retire voice once energy is negligible (frees polyphony slot)
    if (releasing_ && storedEnergyJoules() < 1e-9)
        active_ = false;
}

int CoupledPianoCourse::numModes (int stringIndex) const noexcept
{
    if (stringIndex < 0 || stringIndex >= numStrings_) return 0;
    return strings_[static_cast<size_t>(stringIndex)].numModes;
}

double CoupledPianoCourse::modalFrequencyHz (int stringIndex, int modeIndex) const noexcept
{
    if (stringIndex < 0 || stringIndex >= numStrings_) return 0.0;
    const auto& st = strings_[static_cast<size_t>(stringIndex)];
    if (modeIndex < 0 || modeIndex >= st.numModes) return 0.0;
    return st.modes[static_cast<size_t>(modeIndex)].omega / (2.0 * kPi);
}

double CoupledPianoCourse::storedEnergyJoules() const noexcept
{
    double E = 0.5 * hammerParams_.massKg * hammerVel_ * hammerVel_;

    double meff = bridgeMass_;
    for (int s = 0; s < numStrings_; ++s)
    {
        const auto& p = strings_[static_cast<size_t>(s)].params;
        meff += p.linearDensityKgPerM * p.lengthMetres / 3.0;
    }
    E += 0.5 * meff * bridgeVel_ * bridgeVel_;
    E += 0.5 * meff * bridgeOmega_ * bridgeOmega_ * bridgePos_ * bridgePos_;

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

} // namespace bpbp1
