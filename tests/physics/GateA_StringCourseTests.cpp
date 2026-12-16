/**
 * Gate A — single / course string verification
 *
 * Checks that can run with the current PROVISIONAL scale:
 * 1. Modal frequencies derived solely from physical parameters
 * 2. Inharmonicity (stiff-string dispersion) directionally correct
 * 3. Multi-string course topology
 * 4. Non-zero energy after note-on
 * 5. Basic temporal stability (no NaN / Inf)
 *
 * Still missing for a real Gate A pass:
 * - Measured scale data (current table is PROVISIONAL)
 * - Strict frequency error tolerances against a named instrument
 * - Full lossless energy-drift bound with proper coupling
 * - Spectral partial amplitude checks
 *
 * Project verdict remains FAILED.
 */

#include "physics/CoupledPianoCourse.h"
#include "physics/PianoScale.h"

#include <cmath>
#include <iostream>
#include <cstdlib>
#include <vector>

using namespace gpupiano;

static int failures = 0;

#define EXPECT_TRUE(cond) \
    do { if (!(cond)) { std::cerr << "FAIL: " #cond << " (" << __FILE__ << ":" << __LINE__ << ")\n"; ++failures; } } while (0)

#define EXPECT_NEAR(a, b, tol) \
    do { if (std::abs((a)-(b)) > (tol)) { \
        std::cerr << "FAIL: " << (a) << " vs " << (b) << " tol=" << (tol) \
                  << " (" << __FILE__ << ":" << __LINE__ << ")\n"; ++failures; } } while (0)

int main()
{
    std::cout << "=== Gate A String/Course Tests (PROVISIONAL scale) ===\n";
    std::cout << "Project verdict remains FAILED until measured data + full gates.\n\n";

    // ------------------------------------------------------------------
    // 1. A4 course from scale table
    // ------------------------------------------------------------------
    std::array<StringPhysicalParams, CoupledPianoCourse::kMaxStrings> strings {};
    int numStrings = 0;
    EXPECT_TRUE (PianoScale::fillCourseParams (69, strings, numStrings)); // A4
    EXPECT_TRUE (numStrings >= 1 && numStrings <= 3);
    std::cout << "A4 numStrings = " << numStrings << "\n";
    std::cout << "  L = " << strings[0].lengthMetres << " m\n";
    std::cout << "  T = " << strings[0].tensionNewtons << " N\n";
    std::cout << "  µ = " << strings[0].linearDensityKgPerM << " kg/m\n";

    HammerFeltParams hammer;
    CoupledPianoCourse course;
    EXPECT_TRUE (course.prepare (48000.0, strings, numStrings, hammer));

    const double f1 = course.modalFrequencyHz (0, 0);
    const double f2 = course.modalFrequencyHz (0, 1);
    const double f3 = course.modalFrequencyHz (0, 2);

    std::cout << "  f1 = " << f1 << " Hz\n";
    std::cout << "  f2 = " << f2 << " Hz\n";
    std::cout << "  f3 = " << f3 << " Hz\n";
    std::cout << "  modes = " << course.numModes (0) << "\n";
    std::cout << "  substeps = " << course.internalSubsteps() << "\n";

    EXPECT_TRUE (f1 > 200.0 && f1 < 600.0); // A4 region, provisional scale
    EXPECT_TRUE (f2 > f1);
    EXPECT_TRUE (f3 > f2);

    // Inharmonicity: stiff string raises partials
    if (f1 > 0.0)
    {
        const double r2 = f2 / (2.0 * f1);
        const double r3 = f3 / (3.0 * f1);
        std::cout << "  f2/(2*f1) = " << r2 << "\n";
        std::cout << "  f3/(3*f1) = " << r3 << "\n";
        EXPECT_TRUE (r2 > 1.0);
        EXPECT_TRUE (r3 > 1.0);
    }

    // ------------------------------------------------------------------
    // 2. Note-on produces energy and finite output path
    // ------------------------------------------------------------------
    course.noteOn (2.0); // 2 m/s hammer
    double peakEnergy = 0.0;
    for (int i = 0; i < 4800; ++i) // 100 ms
    {
        course.renderNextSample();
        const double E = course.storedEnergyJoules();
        peakEnergy = std::max (peakEnergy, E);
        EXPECT_TRUE (std::isfinite (E));
        EXPECT_TRUE (std::isfinite (course.hammerForceNewtons()));
        EXPECT_TRUE (std::isfinite (course.bridgeDriveForceNewtons()));
    }
    std::cout << "  peak stored energy = " << peakEnergy << " J\n";
    std::cout << "  last hammer force  = " << course.hammerForceNewtons() << " N\n";
    std::cout << "  last bridge force  = " << course.bridgeDriveForceNewtons() << " N\n";
    EXPECT_TRUE (peakEnergy > 0.0);

    // ------------------------------------------------------------------
    // 3. Several registers
    // ------------------------------------------------------------------
    const int testNotes[] = { 21, 33, 45, 57, 69, 81, 93, 105 };
    for (int midi : testNotes)
    {
        std::array<StringPhysicalParams, CoupledPianoCourse::kMaxStrings> s {};
        int n = 0;
        if (! PianoScale::fillCourseParams (midi, s, n))
        {
            std::cerr << "FAIL: no scale data for MIDI " << midi << "\n";
            ++failures;
            continue;
        }
        CoupledPianoCourse c;
        EXPECT_TRUE (c.prepare (48000.0, s, n, hammer));
        const double f = c.modalFrequencyHz (0, 0);
        std::cout << "  MIDI " << midi << "  f1=" << f << " Hz  strings=" << n
                  << "  modes=" << c.numModes (0) << "\n";
        EXPECT_TRUE (f > 0.0);
        EXPECT_TRUE (c.numModes (0) >= 4);
    }

    // ------------------------------------------------------------------
    // 4. Invalid indices
    // ------------------------------------------------------------------
    EXPECT_NEAR (course.modalFrequencyHz (-1, 0), 0.0, 0.0);
    EXPECT_NEAR (course.modalFrequencyHz (0, 999), 0.0, 0.0);

    std::cout << "\n=== Gate A summary: " << failures << " failure(s) ===\n";
    std::cout << "Remember: PROVISIONAL scale + incomplete coupling → still FAILED.\n";
    return failures > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}
