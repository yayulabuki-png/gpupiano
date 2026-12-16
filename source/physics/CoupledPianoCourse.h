#pragma once

#include <array>
#include <cstdint>

namespace gpupiano {

struct StringPhysicalParams
{
    double lengthMetres          { 0.0 };
    double tensionNewtons        { 0.0 };
    double linearDensityKgPerM   { 0.0 };
    double bendingStiffnessNm2   { 0.0 };
    double detuneRatio           { 1.0 };
    double sigma0                { 0.0 }; // s^-1  PROVISIONAL
    double sigma1                { 0.0 }; // m²/s  PROVISIONAL
};

/**
 * Hammer / felt parameters.
 * Target: Stulov (1995) hereditary exponential kernel.
 * F = F0 * (u^p - eps * z),  tau * dz/dt = u^p - z
 * Current coefficients remain PROVISIONAL until instrument-fitted.
 */
struct HammerFeltParams
{
    double massKg                { 0.009 };
    double f0Newtons             { 1.5e4 }; // PROVISIONAL force scale
    double exponentP             { 2.8 };   // PROVISIONAL
    double epsilon               { 0.95 };  // PROVISIONAL hysteresis depth
    double tauSeconds            { 5.0e-6 }; // PROVISIONAL relaxation time
    double maxForceNewtons       { 5000.0 };
    double contactPositionRatio  { 0.12 };
    bool   enableFeltDissipation { true };  // false → conservative contact for energy tests
};

class CoupledPianoCourse
{
public:
    static constexpr int kMaxStrings = 3;
    static constexpr int kMaxModesPerString = 48;

    CoupledPianoCourse() = default;

    bool prepare (double sampleRateHz,
                  const std::array<StringPhysicalParams, kMaxStrings>& strings,
                  int numStrings,
                  const HammerFeltParams& hammer);

    void reset();
    void noteOn (double hammerVelocityMetresPerSecond);
    void noteOff();
    void renderNextSample();

    int    numActiveStrings() const noexcept { return numStrings_; }
    int    numModes (int stringIndex) const noexcept;
    double modalFrequencyHz (int stringIndex, int modeIndex) const noexcept;
    double bridgeDriveForceNewtons() const noexcept { return lastBridgeDriveForce_; }
    double storedEnergyJoules() const noexcept;
    double hammerForceNewtons() const noexcept { return lastHammerForce_; }
    double peakHammerForceNewtons() const noexcept { return peakHammerForce_; }
    int    internalSubsteps() const noexcept { return internalSubsteps_; }
    bool   isActive() const noexcept { return active_; }
    int    contactSampleCount() const noexcept { return contactSamples_; }

private:
    struct ModeState
    {
        double omega { 0.0 };
        double mass  { 0.0 };
        double q     { 0.0 };
        double v     { 0.0 };
        double sigma { 0.0 };
        double shapeAtContact { 0.0 };
        double shapeAtBridge  { 0.0 };
    };

    struct StringState
    {
        StringPhysicalParams params;
        int numModes { 0 };
        std::array<ModeState, kMaxModesPerString> modes {};
    };

    double sampleRate_ { 48000.0 };
    double dt_         { 1.0 / 48000.0 };
    int    numStrings_ { 0 };
    int    internalSubsteps_ { 1 };

    std::array<StringState, kMaxStrings> strings_ {};
    HammerFeltParams hammerParams_ {};

    double hammerPos_ { 0.0 };
    double hammerVel_ { 0.0 };
    double feltZ_     { 0.0 }; // Stulov memory state

    double bridgePos_ { 0.0 };
    double bridgeVel_ { 0.0 };
    double bridgeMass_  { 0.12 };
    double bridgeOmega_ { 2.0 * 3.141592653589793 * 80.0 };
    double bridgeSigma_ { 0.65 };

    double lastBridgeDriveForce_ { 0.0 };
    double lastHammerForce_      { 0.0 };
    double peakHammerForce_      { 0.0 };
    int    contactSamples_       { 0 };
    bool   active_               { false };
    bool   releasing_            { false };

    void rebuildModes();
    double computeContactForce (double compression, double h);
};

} // namespace gpupiano
