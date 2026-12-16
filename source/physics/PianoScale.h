#pragma once

#include "physics/CoupledPianoCourse.h"
#include <array>
#include <cstdint>

namespace gpupiano {

struct ScaleEntry
{
    int    midiNote            { 0 };
    int    numStrings          { 1 };
    double lengthMetres        { 0.0 };
    double tensionNewtons      { 0.0 };
    double linearDensityKgPerM { 0.0 };
    double coreDiameterMetres  { 0.0 };
};

class PianoScale
{
public:
    static constexpr int kNumKeys = 88;
    static constexpr int kLowestMidi = 21;
    static constexpr int kHighestMidi = 108;

    static const ScaleEntry* entryForMidi (int midiNote) noexcept;

    static bool fillCourseParams (int midiNote,
                                  std::array<StringPhysicalParams, CoupledPianoCourse::kMaxStrings>& outStrings,
                                  int& outNumStrings) noexcept;

    /** PROVISIONAL register-dependent hammer mass (kg). */
    static double hammerMassKg (int midiNote) noexcept;

    /** PROVISIONAL contact position ratio (fraction of speaking length from agraffe). */
    static double contactPositionRatio (int midiNote) noexcept;

    static constexpr double kSteelYoungModulus = 200e9;

private:
    static const std::array<ScaleEntry, kNumKeys> table_;
    static double unisonSpreadCents (int midiNote) noexcept;
};

} // namespace gpupiano
