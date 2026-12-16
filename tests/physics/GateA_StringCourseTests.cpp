/**
 * Gate A — single / course string verification (scaffolding).
 *
 * Required checks (to be implemented fully):
 * 1. Modal frequencies derived solely from physical scale parameters.
 * 2. Inharmonicity matches stiff-string dispersion relation within tight tolerance.
 * 3. Frequency-dependent loss coefficients produce expected decay (once calibrated).
 * 4. Temporal convergence of bridge velocity / energy at 1×, 2×, 4× substeps.
 * 5. Lossless energy drift bound.
 *
 * Until these pass on Windows CI with real scale data, the project remains FAILED.
 */

#include "physics/CoupledPianoCourse.h"
#include "physics/PianoScale.h"

#include <cmath>
#include <iostream>
#include <cstdlib>

using namespace gpupiano;

static int failures = 0;

#define EXPECT_TRUE(cond) \
    do { if (!(cond)) { std::cerr << "FAIL: " #cond << " at " << __FILE__ << ":" << __LINE__ << "\n"; ++failures; } } while (0)

#define EXPECT_NEAR(a, b, tol) \
    do { if (std::abs((a)-(b)) > (tol)) { \
        std::cerr << "FAIL: " << (a) << " vs " << (b) << " tol " << (tol) \
                  << " at " << __FILE__ << ":" << __LINE__ << "\n"; ++failures; } } while (0)

int main()
{
    std::cout << "Gate A scaffolding — project verdict remains FAILED\n";

    // ------------------------------------------------------------------
    // 1. Modal frequency from physical parameters (independent of MIDI pitch)
    // ------------------------------------------------------------------
    StringPhysicalParams a4 {};
    a4.lengthMetres        = 0.40;          // illustrative only — replace with real scale
    a4.tensionNewtons      = 800.0;
    a4.linearDensityKgPerM = 0.005;
    a4.bendingStiffnessNm2 = 0.0002;
    a4.detuneRatio         = 1.0;

    std::array<StringPhysicalParams, CoupledPianoCourse::kMaxStrings> strings {};
    strings[0] = a4;

    HammerFeltParams hammer {};

    CoupledPianoCourse course;
    EXPECT_TRUE (course.prepare (48000.0, strings, 1, hammer));

    const double f1 = course.modalFrequencyHz (0, 0);
    const double f2 = course.modalFrequencyHz (0, 1);

    std::cout << "  illustrative f1 = " << f1 << " Hz\n";
    std::cout << "  illustrative f2 = " << f2 << " Hz\n";

    EXPECT_TRUE (f1 > 0.0);
    EXPECT_TRUE (f2 > f1);

    // Inharmonicity: f2 / (2*f1) should be > 1 for stiff string
    if (f1 > 0.0)
    {
        const double ratio = f2 / (2.0 * f1);
        std::cout << "  partial ratio f2/(2*f1) = " << ratio << "\n";
        EXPECT_TRUE (ratio > 1.0); // stiffness raises partials
    }

    // ------------------------------------------------------------------
    // 2. Invalid indices return zero
    // ------------------------------------------------------------------
    EXPECT_NEAR (course.modalFrequencyHz (-1, 0), 0.0, 0.0);
    EXPECT_NEAR (course.modalFrequencyHz (0, 999), 0.0, 0.0);

    // ------------------------------------------------------------------
    // 3. PianoScale placeholder currently has zero physical data → must fail gracefully
    // ------------------------------------------------------------------
    std::array<StringPhysicalParams, CoupledPianoCourse::kMaxStrings> scaleStrings {};
    int n = 0;
    const bool filled = PianoScale::fillCourseParams (60, scaleStrings, n);
    // With the current zeroed table this should return false
    EXPECT_TRUE (! filled || scaleStrings[0].lengthMetres > 0.0);

    if (failures == 0)
        std::cout << "Gate A scaffolding checks completed (no failures in placeholders)\n";
    else
        std::cout << "Gate A scaffolding: " << failures << " failure(s)\n";

    // Even if this process returns 0, the project verdict is still FAILED
    // because real scale data, energy balance, and spectral tests are missing.
    return failures > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}
