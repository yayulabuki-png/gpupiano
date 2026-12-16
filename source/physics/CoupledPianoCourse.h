#pragma once

#include <array>
#include <cstdint>

namespace gpupiano {

class Soundboard; // forward

struct StringPhysicalParams
{
    double lengthMetres          { 0.0 };
    double tensionNewtons        { 0.0 };
    double linearDensityKgPerM   { 0.0 };
    double bendingStiffnessNm2   { 0.0 };
    double detuneRatio           { 1.0 };
    double sigma0                { 0.0 };
    double sigma1                { 0.0 };
};

struct HammerFeltParams
{
    double massKg                { 0.009 };
    double f0Newtons             { 1.5e4 };
    double exponentP             { 2.8 };
    double epsilon               { 0.95 };
    double tauSeconds            { 5.0e-6 };
    double maxForceNewtons       { 5000.0 };
    double contactPositionRatio  { 0.12 };
    bool   enableFeltDissipation { true };
};

/**
 * Coupled piano course: 1 shared hammer, 1..3 strings, 1 shared moving bridge.
 *
 * Displacement on each string:
 *   y(x,t) = Σ_n q_n(t) sin(n π x / L) + b(t) * (x / L)
 * Agraffe end fixed (x=0), bridge end at x=L has coordinate b(t).
 *
 * PROVISIONAL: explicit staggered integration; energy balance is diagnostic only.
 * Stulov felt is rate-dependent exponential memory approximation, not full hereditary integral.
 * Bridge admittance is a simple mass-spring, not measured.
 */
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

    /** Optional shared board (one-way force feed for now). */
    void attachSoundboard (Soundboard* board, double normalizedKeyPosition);

    void reset();
    void noteOn (double hammerVelocityMetresPerSecond);
    void noteOff();
    void renderNextSample();

    int    numActiveStrings() const noexcept { return numStrings_; }
    int    numModes (int stringIndex) const noexcept;
    double modalFrequencyHz (int stringIndex, int modeIndex) const noexcept;
    double bridgeDriveForceNewtons() const noexcept { return lastBridgeDriveForce_; }
    double bridgeDisplacement() const noexcept { return bridgePos_; }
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
        double crossBridge    { 0.0 }; // μ L (-1)^{n+1} / (n π)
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
    double feltZ_     { 0.0 };

    // Shared moving bridge coordinate b(t)
    double bridgePos_ { 0.0 };
    double bridgeVel_ { 0.0 };
    double bridgeMass_  { 0.12 };   // PROVISIONAL kg
    double bridgeOmega_ { 2.0 * 3.141592653589793 * 80.0 }; // PROVISIONAL
    double bridgeSigma_ { 0.65 };   // PROVISIONAL

    Soundboard* board_ { nullptr };
    double keyPosition_ { 0.5 };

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
