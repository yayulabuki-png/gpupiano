#pragma once

#include <array>
#include <cstdint>
#include <vector>

namespace gpupiano {

/**
 * Physical parameters for one speaking string (derived from scale table).
 * Never back-solved from MIDI frequency.
 */
struct StringPhysicalParams
{
    double lengthMetres          { 0.0 };   // speaking length L
    double tensionNewtons        { 0.0 };   // T
    double linearDensityKgPerM   { 0.0 };   // µ
    double bendingStiffnessNm2   { 0.0 };   // EI (core approximation for wound strings)
    double detuneRatio           { 1.0 };   // frequency multiplier for unison (e.g. 2^(cents/1200))
    double sigma0                { 0.0 };   // frequency-independent loss (s^-1) — PROVISIONAL until calibrated
    double sigma1                { 0.0 };   // frequency-dependent loss coefficient — PROVISIONAL
};

/**
 * Provisional hammer / felt parameters.
 * Target constitutive law is Stulov (1995) hereditary exponential kernel.
 * Current rate-dependent form is explicitly marked PROVISIONAL.
 */
struct HammerFeltParams
{
    double massKg                { 0.009 }; // PROVISIONAL
    double stiffnessK            { 4.0e8 }; // PROVISIONAL (N/m^p scale)
    double exponentP             { 2.5 };   // PROVISIONAL
    double relaxationTimeSeconds { 0.00025 }; // PROVISIONAL rate-dependent approximation
    double maxForceNewtons       { 5000.0 };
};

/**
 * CoupledPianoCourse — sole production voice model.
 *
 * One shared hammer, 1–3 independent stiff-string modal banks,
 * one shared moving-bridge coordinate with inertial coupling.
 *
 * This header defines the public interface and diagnostic hooks required
 * by Gate A–C. Implementation is incomplete scaffolding; project verdict
 * remains FAILED until energy, spectral, and listening gates pass.
 */
class CoupledPianoCourse
{
public:
    static constexpr int kMaxStrings = 3;
    static constexpr int kMaxModesPerString = 64;

    CoupledPianoCourse() = default;

    /** Prepare the course for the given sample rate and string set. */
    bool prepare (double sampleRateHz,
                  const std::array<StringPhysicalParams, kMaxStrings>& strings,
                  int numStrings,
                  const HammerFeltParams& hammer);

    /** Reset all state to silence. */
    void reset();

    /** Trigger a note with hammer velocity (m/s). */
    void noteOn (double hammerVelocityMetresPerSecond);

    /** Begin release damping (proxy until physical damper model exists). */
    void noteOff();

    /** Advance the whole course by one output sample (internal substeps handled inside). */
    void renderNextSample();

    // ------------------------------------------------------------------
    // Diagnostics (Gate A / B / C)
    // ------------------------------------------------------------------
    int    numActiveStrings() const noexcept { return numStrings_; }
    int    numModes (int stringIndex) const noexcept;
    double modalFrequencyHz (int stringIndex, int modeIndex) const noexcept;
    double bridgeDriveForceNewtons() const noexcept { return lastBridgeDriveForce_; }
    double storedEnergyJoules() const noexcept;
    double hammerForceNewtons() const noexcept { return lastHammerForce_; }
    int    internalSubsteps() const noexcept { return internalSubsteps_; }

private:
    double sampleRate_ { 48000.0 };
    int    numStrings_ { 0 };
    int    internalSubsteps_ { 1 };

    std::array<StringPhysicalParams, kMaxStrings> stringParams_ {};
    HammerFeltParams hammerParams_ {};

    // Modal state placeholders (to be filled by implementation)
    // q[string][mode], dq/dt, etc.

    double lastBridgeDriveForce_ { 0.0 };
    double lastHammerForce_      { 0.0 };
    bool   active_               { false };
    bool   releasing_            { false };
};

} // namespace gpupiano
