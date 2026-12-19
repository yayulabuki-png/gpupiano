#pragma once

#include <array>
#include <cmath>
#include <cstdint>

namespace bpbp1 {

struct StringPhysicalParams
{
    double lengthMetres          { 0.0 };
    double tensionNewtons        { 0.0 };
    double linearDensityKgPerM   { 0.0 };
    double bendingStiffnessNm2   { 0.0 };
    double sigma0                { 0.5 };
    double sigma1                { 1.0e-5 };
    double detuneRatio           { 1.0 };
};

struct HammerFeltParams
{
    double massKg                { 0.009 };
    double contactPositionRatio  { 0.12 };
    double f0Newtons             { 8.0e12 };
    double exponentP             { 2.25 };
    double epsilon               { 0.70 };
    double tauSeconds            { 1.2e-5 };   // loading memory time
    double tauUnloadSeconds      { 3.6e-5 };   // slower unload (felt hysteresis)
    double maxForceNewtons       { 5000.0 };
    bool   enableFeltDissipation { true };
};

class Soundboard;

class CoupledPianoCourse
{
public:
    static constexpr int kMaxStrings = 3;
    static constexpr int kMaxModesPerString = 48;

    bool prepare (double sampleRateHz,
                  const std::array<StringPhysicalParams, kMaxStrings>& strings,
                  int numStrings,
                  const HammerFeltParams& hammer);

    void attachSoundboard (Soundboard* board, double normalizedKeyPosition);
    void setHammerParams (const HammerFeltParams& hammer) noexcept;

    void reset();
    void noteOn (double hammerVelocityMetresPerSecond);
    void noteOff();
    // Partial damper (half-pedal): amount 0..1 (1 = full felt mute)
    void noteOffWithDamper (double amount01);
    // Update damper target while already releasing (continuous half-pedal)
    void setDamperTarget (double amount01) noexcept;

    void renderNextSample();

    bool   isActive() const noexcept { return active_; }
    int    numActiveStrings() const noexcept { return numStrings_; }
    int    numModes (int stringIndex) const noexcept;
    double modalFrequencyHz (int stringIndex, int modeIndex) const noexcept;
    double storedEnergyJoules() const noexcept;
    double hammerForceNewtons() const noexcept { return lastHammerForce_; }
    double peakHammerForceNewtons() const noexcept { return peakHammerForce_; }
    double bridgeDisplacement() const noexcept { return bridgePos_; }
    double cumulativeBridgeWork() const noexcept { return cumBridgeWork_; }
    double cumulativeHammerWork() const noexcept { return cumHammerWork_; }
    int contactSampleCount() const noexcept { return contactSamples_; }
    double contactDurationSeconds() const noexcept
    {
        return contactSamples_ / sampleRate_;
    }
    int    internalSubsteps() const noexcept { return internalSubsteps_; }
    // PROVISIONAL: small direct radiation from contact-region velocity (attack)
    double stringRadiationProxy() const noexcept { return lastStringRad_; }

private:
    struct Mode
    {
        double omega { 0.0 };
        double mass  { 1.0 };
        double sigma { 0.0 };
        double q     { 0.0 };
        double v     { 0.0 };
        double shapeAtContact { 0.0 };
        double slopeAtBridge  { 0.0 };
        double crossBridge    { 0.0 };
    };

    struct StringState
    {
        StringPhysicalParams params {};
        int numModes { 0 };
        std::array<Mode, kMaxModesPerString> modes {};
    };

    void rebuildModes();
    double computeContactForce (double compression, double h);

    double sampleRate_ { 48000.0 };
    double dt_         { 1.0 / 48000.0 };
    int    internalSubsteps_ { 4 };
    int    numStrings_ { 0 };

    std::array<StringState, kMaxStrings> strings_ {};
    HammerFeltParams hammerParams_ {};

    double hammerPos_ { 0.0 };
    double hammerVel_ { 0.0 };
    double feltZ_     { 0.0 };
    double prevCompression_ { 0.0 };
    double contactRatioOverride_ { -1.0 }; // <0 → use hammerParams_

    double bridgePos_ { 0.0 };
    double bridgeVel_ { 0.0 };
    double bridgeMass_  { 0.04 };
    double bridgeOmega_ { 2.0 * 3.14159265358979323846 * 80.0 };
    double bridgeSigma_ { 2.5 };

    Soundboard* board_ { nullptr };
    double keyPosition_ { 0.5 };

    double lastBridgeDriveForce_ { 0.0 };
    double lastHammerForce_ { 0.0 };
    double peakHammerForce_ { 0.0 };
    double lastStringRad_ { 0.0 };
    int    contactSamples_ { 0 };

    bool   active_    { false };
    bool   releasing_ { false };
    double damperAmount_ { 0.0 };
    double damperTarget_ { 1.0 };

    double cumBridgeWork_ { 0.0 };
    double cumHammerWork_ { 0.0 };
    double peakEnergy_ { 0.0 };
    double prevBridgePos_ { 0.0 };
    double prevHammerPos_ { 0.0 };
};

} // namespace bpbp1
