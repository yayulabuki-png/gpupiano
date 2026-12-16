#pragma once

#include "physics/CoupledPianoCourse.h"
#include <array>
#include <cstdint>

namespace gpupiano {

/**
 * 88-key physical scale table interface.
 * Parameters must come from a documented mensura.
 * MIDI note number is used only as an index; it never determines µ or T.
 */
struct ScaleEntry
{
    int    midiNote            { 0 };   // 21–108
    int    numStrings          { 1 };   // 1, 2 or 3
    double lengthMetres        { 0.0 };
    double tensionNewtons      { 0.0 }; // per string
    double linearDensityKgPerM { 0.0 };
    double coreDiameterMetres  { 0.0 }; // for EI approximation
};

class PianoScale
{
public:
    static constexpr int kNumKeys = 88;
    static constexpr int kLowestMidi = 21;  // A0
    static constexpr int kHighestMidi = 108; // C8

    /** Return the scale entry for a MIDI note, or nullptr if out of range. */
    static const ScaleEntry* entryForMidi (int midiNote) noexcept;

    /**
     * Fill StringPhysicalParams array for the given MIDI note.
     * Applies a documented default unison detuning envelope (Kirk-inspired).
     * Returns false if the entry has no usable physical data.
     */
    static bool fillCourseParams (int midiNote,
                                  std::array<StringPhysicalParams, CoupledPianoCourse::kMaxStrings>& outStrings,
                                  int& outNumStrings) noexcept;

    /**
     * PROVISIONAL register-dependent hammer mass (kg).
     * Bass heavier, treble lighter – typical manufacturing trend, not measured.
     */
    static double hammerMassKg (int midiNote) noexcept;

    /** Steel Young's modulus used for core EI approximation (Pa). */
    static constexpr double kSteelYoungModulus = 200e9;

private:
    static const std::array<ScaleEntry, kNumKeys> table_;

    /** Default unison spread in cents (symmetric, zero centroid). PROVISIONAL. */
    static double unisonSpreadCents (int midiNote) noexcept;
};

} // namespace gpupiano
