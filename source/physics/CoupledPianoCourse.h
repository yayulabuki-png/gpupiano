#pragma once

#include <array>
#include <cstdint>
#include <vector>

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

struct HammerFeltParams
{
    double massKg                { 0.009 };
    double stiffnessK            { 4.5e8 }; // PROVISIONAL
    double exponentP             { 2.8 };   // PROVISIONAL
    double relaxationTimeSeconds { 0.00025 }; // PROVISIONAL rate-dependent
    double maxForceNewtons       { 5000.0 };
    double contactPositionRatio  { 0.12 };  // fraction of length from agraffe
};

/**
 * CoupledPianoCourse — sole production voice model (scaffolding → minimal modal engine).
 *
 * One shared hammer, 1–3 stiff-string modal banks, one shared bridge coordinate.
 * Current time integration is a simple explicit modal update with unilateral
 * rate-dependent felt (PROVISIONAL). Moving-bridge admittance and full
 * energy-consistent scheme are not yet present.
 *
 * Project verdict remains FAILED until Gates A–F pass with measured data.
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

    void reset();
    void noteOn (double hammerVelocityMetresPerSecond);
    void noteOff();
    void renderNextSample();

    // Diagnostics
    int    numActiveStrings() const noexcept { return numStrings_; }
    int    numModes (int stringIndex) const noexcept;
    double modalFrequencyHz (int stringIndex, int modeIndex) const noexcept;
    double bridgeDriveForceNewtons() const noexcept { return lastBridgeDriveForce_; }
    double storedEnergyJoules() const noexcept;
    double hammerForceNewtons() const noexcept { return lastHammerForce_; }
    int    internalSubsteps() const noexcept { return internalSubsteps_; }
    bool   isActive() const noexcept { return active_; }

private:
    struct ModeState
    {
        double omega { 0.0 };   // rad/s
        double mass  { 0.0 };   // modal mass µL/2
        double q     { 0.0 };   // displacement
        double v     { 0.0 };   // velocity
        double sigma { 0.0 };   // damping (s^-1)
        double shapeAtContact { 0.0 }; // sin(nπ x_c / L)
        double shapeAtBridge  { 0.0 }; // sin(nπ * almost 1)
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

    // Shared hammer
    double hammerPos_ { 0.0 };
    double hammerVel_ { 0.0 };
    double feltZ_     { 0.0 }; // simple memory state (PROVISIONAL)

    // Shared bridge coordinate (single oscillator, PROVISIONAL)
    double bridgePos_ { 0.0 };
    double bridgeVel_ { 0.0 };
    double bridgeMass_ { 0.12 };     // PROVISIONAL
    double bridgeOmega_ { 2.0 * 3.141592653589793 * 80.0 }; // PROVISIONAL
    double bridgeSigma_ { 0.65 };    // PROVISIONAL

    double lastBridgeDriveForce_ { 0.0 };
    double lastHammerForce_      { 0.0 };
    bool   active_               { false };
    bool   releasing_            { false };

    void rebuildModes();
    double computeContactForce (double compression, double compressionRate) const;
};

} // namespace gpupiano
