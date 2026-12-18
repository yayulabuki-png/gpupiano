#pragma once

#include <array>
#include <cmath>

namespace bpbp1 {

class Soundboard
{
public:
    static constexpr int kMaxModes = 24;

    struct Mode
    {
        double omega { 0.0 };
        double mass  { 1.0 };
        double sigma { 0.0 };
        double q     { 0.0 };
        double v     { 0.0 };
        double baseResidue { 1.0 };
        double radiationWeight { 0.0 };
    };

    bool prepare (double sampleRateHz, int numModes = 12);
    void reset();

    void addForce (double forceNewtons, double normalizedKeyPosition);
    void renderNextSample();

    double radiationProxy() const noexcept { return lastRadiation_; }
    double lastAbsorbedForce() const noexcept { return lastAbsorbedForce_; }
    double storedEnergy() const noexcept;
    int    numModes() const noexcept { return nModes_; }
    double modeFrequencyHz (int i) const noexcept;

private:
    double sampleRate_ { 48000.0 };
    double dt_ { 1.0 / 48000.0 };
    int    nModes_ { 0 };
    std::array<Mode, kMaxModes> modes_ {};
    double pendingForce_ { 0.0 };
    double pendingPos_ { 0.5 };
    double pendingPosWeight_ { 0.0 }; // |F| accumulator for spatial blend
    double lastRadiation_ { 0.0 };
    double lastAbsorbedForce_ { 0.0 };
    double hpState_ { 0.0 };
    double hpCoeff_ { 0.995 };
};

} // namespace bpbp1
