#pragma once

#include <array>
#include <cmath>

namespace gpupiano {

/**
 * Shared reduced soundboard modal bank (PROVISIONAL).
 *
 * One-way force → modal velocity path for diagnostics.
 * Modal frequencies / masses / radiation weights are NOT measured.
 * Must be replaced with fitted orthotropic / ribbed / measured basis
 * before any acoustic claim (Suzuki, Boutillon & Ege, Miranda Valiente et al.).
 */
class Soundboard
{
public:
    static constexpr int kMaxModes = 24;

    struct Mode
    {
        double omega { 0.0 };      // rad/s
        double mass  { 1.0 };      // modal mass
        double sigma { 0.0 };      // damping
        double q     { 0.0 };
        double v     { 0.0 };
        double baseResidue { 1.0 }; // force coupling strength baseline
        double radiationWeight { 0.0 }; // PROVISIONAL monopole weight
    };

    bool prepare (double sampleRateHz, int numModes = 12);
    void reset();

    /** Apply force at a normalized key position [0,1] for one sample. */
    void addForce (double forceNewtons, double normalizedKeyPosition);

    /** Advance board state by one output sample (internal substeps optional). */
    void renderNextSample();

    /** Diagnostic radiation proxy (NOT calibrated Pa). */
    double radiationProxy() const noexcept { return lastRadiation_; }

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
    double lastRadiation_ { 0.0 };
};

} // namespace gpupiano
