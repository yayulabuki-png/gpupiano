#pragma once

/**
 * Isolated research prototype for a moving-endpoint string.
 *
 * Displacement representation:
 *   y(x,t) = Σ q_n(t) sin(nπx/L) + b(t) * (x/L)
 *
 * where b(t) is the dynamic bridge-end coordinate (agraffe end fixed at 0).
 * This is the mathematically consistent alternative to fixed-fixed + interior
 * force pickup. Derived from the reduced Lagrangian with inertial cross terms.
 *
 * NOT connected to CoupledPianoCourse or any audio path yet.
 * Energy regression and Windows validation required before any integration.
 *
 * References:
 *   Chabassier, Chaigne & Joly (2014) Part 1 – moving bridge-side condition
 *   Ege & Chaigne (2012) – bridge input admittance as termination
 *   Chabassier & Joly (2010) – energy-preserving schemes
 */

#include <array>
#include <vector>

namespace gpupiano {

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
        double bridgeMassKg        { 0.12 };   // PROVISIONAL
        double bridgeOmega         { 500.0 };  // rad/s PROVISIONAL
        double bridgeSigma         { 0.0 };    // set 0 for lossless tests
        int    numModes            { 32 };
    };

    bool prepare (double sampleRateHz, const Params& params);
    void reset();
    void setHammer (double massKg, double velocity, double contactRatio);
    void renderSubstep (double h); // advance one internal step

    double bridgeDisplacement() const noexcept { return b_; }
    double bridgeVelocity() const noexcept { return bDot_; }
    double storedEnergy() const noexcept;
    double modalFrequencyHz (int modeIndex) const noexcept;
    int    numModes() const noexcept { return nModes_; }

private:
    Params p_ {};
    double sampleRate_ { 48000.0 };
    int    nModes_ { 0 };

    // Modal coordinates q_n, velocities
    std::array<double, kMaxModes> q_ {};
    std::array<double, kMaxModes> qDot_ {};
    std::array<double, kMaxModes> omega_ {};
    std::array<double, kMaxModes> modalMass_ {};
    std::array<double, kMaxModes> cross_ {};   // inertial coupling μL (-1)^{n+1}/(nπ)
    std::array<double, kMaxModes> sigma_ {};
    std::array<double, kMaxModes> shapeC_ {};  // shape at contact

    // Bridge coordinate
    double b_    { 0.0 };
    double bDot_ { 0.0 };
    double bridgeMassEff_ { 0.0 }; // includes μL/3 endpoint contribution

    // Hammer (single, for isolated test)
    double hammerMass_ { 0.009 };
    double hammerPos_  { 0.0 };
    double hammerVel_  { 0.0 };
    double contactRatio_ { 0.12 };
    double feltK_ { 4e8 };
    double feltP_ { 2.5 };
};

} // namespace gpupiano
