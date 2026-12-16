#pragma once

/**
 * Isolated research prototype for a moving-endpoint string.
 * NOT connected to CoupledPianoCourse or any audio path yet.
 */

#include <array>
#include <vector>

namespace bpbp1 {

class MovingBridgeString
{
public:
    static constexpr int kMaxModes = 64;

    struct Params
    {
        double lengthMetres        { 0.4 };
        double tensionNewtons      { 800.0 };
        double linearDensityKgPerM { 0.005 };
        double bendingStiffnessNm2 { 0.0002 };
        double sigma0              { 0.0 };
        double sigma1              { 0.0 };
        double bridgeMassKg        { 0.12 };
        double bridgeOmega         { 500.0 };
        double bridgeSigma         { 0.0 };
        int    numModes            { 32 };
    };

    bool prepare (double sampleRateHz, const Params& params);
    void reset();
    void setHammer (double massKg, double velocity, double contactRatio);
    void renderSubstep (double h);

    double bridgeDisplacement() const noexcept { return b_; }
    double bridgeVelocity() const noexcept { return bDot_; }
    double storedEnergy() const noexcept;
    double modalFrequencyHz (int modeIndex) const noexcept;
    int    numModes() const noexcept { return nModes_; }

private:
    Params p_ {};
    double sampleRate_ { 48000.0 };
    int    nModes_ { 0 };

    std::array<double, kMaxModes> q_ {};
    std::array<double, kMaxModes> qDot_ {};
    std::array<double, kMaxModes> omega_ {};
    std::array<double, kMaxModes> modalMass_ {};
    std::array<double, kMaxModes> cross_ {};
    std::array<double, kMaxModes> sigma_ {};
    std::array<double, kMaxModes> shapeC_ {};

    double b_    { 0.0 };
    double bDot_ { 0.0 };
    double bridgeMassEff_ { 0.0 };

    double hammerMass_ { 0.009 };
    double hammerPos_  { 0.0 };
    double hammerVel_  { 0.0 };
    double contactRatio_ { 0.12 };
    double feltK_ { 4e8 };
    double feltP_ { 2.5 };
};

} // namespace bpbp1
