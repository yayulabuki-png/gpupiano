#include "physics/MovingBridgeString.h"
#include <cmath>
#include <algorithm>

namespace gpupiano {

namespace {
constexpr double kPi = 3.14159265358979323846;
}

bool MovingBridgeString::prepare (double sampleRateHz, const Params& params)
{
    if (sampleRateHz <= 0.0 || params.lengthMetres <= 0.0)
        return false;

    p_ = params;
    sampleRate_ = sampleRateHz;
    nModes_ = std::clamp (params.numModes, 1, kMaxModes);

    const double L = p_.lengthMetres;
    const double mu = p_.linearDensityKgPerM;
    const double T = p_.tensionNewtons;
    const double EI = p_.bendingStiffnessNm2;

    for (int n = 1; n <= nModes_; ++n)
    {
        const int i = n - 1;
        const double k = n * kPi / L;
        const double k2 = k * k;
        const double omegaSq = (T / mu) * k2 + (EI / mu) * k2 * k2;
        omega_[i] = std::sqrt (std::max (0.0, omegaSq));
        modalMass_[i] = mu * L * 0.5;
        // Inertial cross term from ∫ μ (x/L) sin(nπx/L) dx = μL (-1)^{n+1} / (nπ)
        cross_[i] = mu * L * ((n % 2 == 1) ? 1.0 : -1.0) / (n * kPi);
        sigma_[i] = p_.sigma0 + p_.sigma1 * k2;
        shapeC_[i] = std::sin (n * kPi * contactRatio_);
        q_[i] = 0.0;
        qDot_[i] = 0.0;
    }

    // Endpoint mass contribution μL/3 + bridge mass
    bridgeMassEff_ = p_.bridgeMassKg + mu * L / 3.0;

    reset();
    return true;
}

void MovingBridgeString::reset()
{
    for (int i = 0; i < nModes_; ++i)
    {
        q_[i] = 0.0;
        qDot_[i] = 0.0;
    }
    b_ = 0.0;
    bDot_ = 0.0;
    hammerPos_ = 0.0;
    hammerVel_ = 0.0;
}

void MovingBridgeString::setHammer (double massKg, double velocity, double contactRatio)
{
    hammerMass_ = massKg;
    hammerVel_ = velocity;
    hammerPos_ = 0.0;
    contactRatio_ = contactRatio;
    for (int n = 1; n <= nModes_; ++n)
        shapeC_[n - 1] = std::sin (n * kPi * contactRatio_);
}

void MovingBridgeString::renderSubstep (double h)
{
    // Contact force (simple power law, conservative for energy tests)
    double yC = b_ * contactRatio_; // linear term contribution
    for (int i = 0; i < nModes_; ++i)
        yC += q_[i] * shapeC_[i];

    const double comp = hammerPos_ - yC;
    double F = 0.0;
    if (comp > 0.0)
        F = feltK_ * std::pow (comp, feltP_);

    // Hammer
    hammerVel_ += (-F / hammerMass_) * h;
    hammerPos_ += hammerVel_ * h;

    // Modal forces + bridge coupling (explicit staggered – energy proof pending)
    double bridgeForce = 0.0;
    for (int i = 0; i < nModes_; ++i)
    {
        const double fModal = F * shapeC_[i];
        const double acc = (fModal / modalMass_[i])
                         - sigma_[i] * qDot_[i]
                         - omega_[i] * omega_[i] * q_[i];
        // Cross inertial term approximation (full Schur solve is future work)
        qDot_[i] += acc * h;
        q_[i]    += qDot_[i] * h;
        bridgeForce += modalMass_[i] * omega_[i] * omega_[i] * q_[i] * (0.05); // placeholder residue
    }

    // Tension contribution from linear slope: T * (b/L) / L related term simplified
    const double Tterm = p_.tensionNewtons * b_ / (p_.lengthMetres * p_.lengthMetres);
    const double bAcc = (bridgeForce - Tterm) / bridgeMassEff_
                      - p_.bridgeSigma * bDot_
                      - p_.bridgeOmega * p_.bridgeOmega * b_;
    bDot_ += bAcc * h;
    b_    += bDot_ * h;
}

double MovingBridgeString::storedEnergy() const noexcept
{
    double E = 0.5 * hammerMass_ * hammerVel_ * hammerVel_;
    E += 0.5 * bridgeMassEff_ * bDot_ * bDot_;
    E += 0.5 * bridgeMassEff_ * p_.bridgeOmega * p_.bridgeOmega * b_ * b_;
    for (int i = 0; i < nModes_; ++i)
    {
        E += 0.5 * modalMass_[i] * qDot_[i] * qDot_[i];
        E += 0.5 * modalMass_[i] * omega_[i] * omega_[i] * q_[i] * q_[i];
    }
    return E;
}

double MovingBridgeString::modalFrequencyHz (int modeIndex) const noexcept
{
    if (modeIndex < 0 || modeIndex >= nModes_)
        return 0.0;
    return omega_[modeIndex] / (2.0 * kPi);
}

} // namespace gpupiano
