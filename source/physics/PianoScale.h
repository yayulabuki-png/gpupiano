#pragma once

#include "physics/CoupledPianoCourse.h"
#include <array>
#include <cstdint>

namespace gpupiano {

/**
 * 88-key physical scale table interface.
 * Parameters must come from a documented mensura (e.g. Estonia-Minion).
 * MIDI note number is used only as an index; it never determines µ or T.
 */
struct ScaleEntry
{
    int    midiNote          { 0 };   // 21–108
    int    numStrings        { 1 };   // 1, 2 or 3
    double lengthMetres      { 0.0 };
    double tensionNewtons    { 0.0 }; // per string
    double linearDensityKgPerM { 0.0 };
    double coreDiameterMetres { 0.0 }; // for EI approximation
    // Additional fields (wound status, etc.) to be added as data becomes available.
};

class PianoScale
{
public:
    static constexpr int kNumKeys = 88;
    static constexpr int kLowestMidi = 21; // A0
    static constexpr int kHighestMidi = 108; // C8

    /** Return the scale entry for a MIDI note, or nullptr if out of range. */
    static const ScaleEntry* entryForMidi (int midiNote) noexcept;

    /** Fill StringPhysicalParams array for the given MIDI note (including provisional detuning). */
    static bool fillCourseParams (int midiNote,
                                  std::array<StringPhysicalParams, CoupledPianoCourse::kMaxStrings>& outStrings,
                                  int& outNumStrings) noexcept;

private:
    // Placeholder table — real Estonia-Minion (or other) data must replace this.
    static const std::array<ScaleEntry, kNumKeys> table_;
};

} // namespace gpupiano
