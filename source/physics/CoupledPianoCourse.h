#pragma once

#include <array>
#include <cstdint>

namespace bpbp1 {

class Soundboard;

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
    double f0Newtons             { 8.0e12 };
    double exponentP             { 2.25 };
    double epsilon               { 0.70 };
    double tauSeconds            { 1.2e-5 };
    double maxForceNewtons       { 12000.0 };
    double contactPositionRatio  { 0.12 };
    bool   enableFeltDissipation { true };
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

    void attachSoundboard (Soundboard* board, double normalizedKeyPosition);
    void setHammerParams (const HammerFeltParams& hammer) noexcept;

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
    double contactDurationSeconds() const noexcept
    {
        return sampleRate_ > 0.0
            ? static_cast<double> (contactSamples_) / sampleRate_
            : 0.0;
    }
    double cumulativeBridgeWork() const noexcept { return cumBridgeWork_; }
    double cumulativeHammerWork() const noexcept { return cumHammerWork_; }
    double peakStoredEnergy() const noexcept { return peakEnergy_; }

private:
    struct ModeState
    {
        double omega { 0.0 };
        double mass  { 0.0 };
        double q     { 0.0 };
        double v     { 0.0 };
        double sigma { 0.0 };
        double shapeAtContact { 0.0 };
        double slopeAtBridge  { 0.0 };
        double crossBridge    { 0.0 };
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

    double bridgePos_ { 0.0 };
    double bridgeVel_ { 0.0 };
    double bridgeMass_  { 0.04 };
    double bridgeOmega_ { 2.0 * 3.141592653589793 * 70.0 };
    double bridgeSigma_ { 2.5 };

    Soundboard* board_ { nullptr };
    double keyPosition_ { 0.5 };

    double lastBridgeDriveForce_ { 0.0 };
    double lastHammerForce_      { 0.0 };
    double peakHammerForce_      { 0.0 };
    int    contactSamples_       { 0 };
    bool   active_               { false };
    bool   releasing_            { false };
    double damperAmount_         { 0.0 }; // 0 = open, 1 = full damper
    double cumBridgeWork_        { 0.0 };
    double cumHammerWork_        { 0.0 };
    double peakEnergy_           { 0.0 };
    double prevBridgePos_        { 0.0 };
    double prevHammerPos_        { 0.0 };

    void rebuildModes();
    double computeContactForce (double compression, double h);
};

} // namespace bpbp1
