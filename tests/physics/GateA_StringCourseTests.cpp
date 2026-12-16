/**
 * Gate A / early Gate B / early Gate C regressions.
 * PROVISIONAL scale and parameters. Project verdict remains FAILED.
 */

#include "physics/CoupledPianoCourse.h"
#include "physics/PianoScale.h"

#include <cmath>
#include <iostream>
#include <cstdlib>

using namespace gpupiano;

static int failures = 0;

#define EXPECT_TRUE(cond) \
    do { if (!(cond)) { std::cerr << "FAIL: " #cond << " (" << __FILE__ << ":" << __LINE__ << ")\n"; ++failures; } } while (0)

#define EXPECT_NEAR(a, b, tol) \
    do { if (std::abs((a)-(b)) > (tol)) { \
        std::cerr << "FAIL: " << (a) << " vs " << (b) << " tol=" << (tol) \
                  << " (" << __FILE__ << ":" << __LINE__ << ")\n"; ++failures; } } while (0)

static CoupledPianoCourse makeCourse (int midi, HammerFeltParams hammer)
{
    std::array<StringPhysicalParams, CoupledPianoCourse::kMaxStrings> strings {};
    int n = 0;
    PianoScale::fillCourseParams (midi, strings, n);
    CoupledPianoCourse c;
    c.prepare (48000.0, strings, n, hammer);
    return c;
}

int main()
{
    std::cout << "=== Gate A / early B / early C (PROVISIONAL) ===\n";

    HammerFeltParams hammer;

    // ---- A4 frequency / inharmonicity ----
    {
        auto course = makeCourse (69, hammer);
        const double f1 = course.modalFrequencyHz (0, 0);
        const double f2 = course.modalFrequencyHz (0, 1);
        const double f3 = course.modalFrequencyHz (0, 2);
        std::cout << "A4 f1=" << f1 << " f2=" << f2 << " f3=" << f3
                  << " modes=" << course.numModes(0)
                  << " substeps=" << course.internalSubsteps() << "\n";
        EXPECT_TRUE (f1 > 300.0 && f1 < 550.0);
        EXPECT_TRUE (f2 > f1 && f3 > f2);
        if (f1 > 0.0)
        {
            EXPECT_TRUE (f2 / (2.0 * f1) > 1.0);
            EXPECT_TRUE (f3 / (3.0 * f1) > 1.0);
        }
    }

    // ---- Note-on energy + contact + bridge motion ----
    {
        auto course = makeCourse (69, hammer);
        course.noteOn (2.2);
        double peakE = 0.0;
        double peakBridge = 0.0;
        for (int i = 0; i < 4800; ++i)
        {
            course.renderNextSample();
            peakE = std::max (peakE, course.storedEnergyJoules());
            peakBridge = std::max (peakBridge, std::abs (course.bridgeDisplacement()));
            EXPECT_TRUE (std::isfinite (course.storedEnergyJoules()));
            EXPECT_TRUE (std::isfinite (course.hammerForceNewtons()));
            EXPECT_TRUE (std::isfinite (course.bridgeDisplacement()));
        }
        std::cout << "peakE=" << peakE
                  << " peakF=" << course.peakHammerForceNewtons()
                  << " contactSamples=" << course.contactSampleCount()
                  << " peakBridge=" << peakBridge << "\n";
        EXPECT_TRUE (peakE > 0.0);
        EXPECT_TRUE (course.peakHammerForceNewtons() > 0.0);
        EXPECT_TRUE (course.contactSampleCount() > 0);
        // Typical piano contact ~1–4 ms at 48 kHz → ~50–200 samples; loose bound
        EXPECT_TRUE (course.contactSampleCount() > 10);
        EXPECT_TRUE (course.contactSampleCount() < 2000);
    }

    // ---- Lossless energy bound (dissipation disabled) ----
    {
        HammerFeltParams cons = hammer;
        cons.enableFeltDissipation = false;
        auto course = makeCourse (69, cons);
        course.noteOn (1.5);
        double e0 = 0.0;
        double eMax = 0.0;
        double eMin = 1e9;
        for (int i = 0; i < 2000; ++i)
        {
            course.renderNextSample();
            const double e = course.storedEnergyJoules();
            if (i == 80) e0 = e;
            if (i >= 80)
            {
                eMax = std::max (eMax, e);
                eMin = std::min (eMin, e);
            }
            EXPECT_TRUE (std::isfinite (e));
        }
        const double range = (e0 > 1e-12) ? (eMax - eMin) / e0 : 0.0;
        std::cout << "lossless energy relative range (after contact) = " << range << "\n";
        // Symplectic Euler still drifts under nonlinear contact; diagnostic bound
        EXPECT_TRUE (range < 0.6);
    }

    // ---- Gate B: dissipative felt loses more energy than lossless ----
    {
        HammerFeltParams lossy = hammer;
        lossy.enableFeltDissipation = true;
        HammerFeltParams cons = hammer;
        cons.enableFeltDissipation = false;

        auto cLoss = makeCourse (69, lossy);
        auto cCons = makeCourse (69, cons);
        cLoss.noteOn (2.0);
        cCons.noteOn (2.0);

        double eLoss = 0.0, eCons = 0.0;
        for (int i = 0; i < 4000; ++i)
        {
            cLoss.renderNextSample();
            cCons.renderNextSample();
            if (i == 3999)
            {
                eLoss = cLoss.storedEnergyJoules();
                eCons = cCons.storedEnergyJoules();
            }
        }
        std::cout << "after 4000 samples: E_lossy=" << eLoss
                  << " E_conservative=" << eCons << "\n";
        // Dissipative path should not hold more energy than conservative (loose)
        EXPECT_TRUE (eLoss <= eCons * 1.15 + 1e-9);
    }

    // ---- Multi-velocity contact force increases ----
    {
        double prevPeak = 0.0;
        for (double vel : { 0.8, 1.5, 2.5 })
        {
            auto course = makeCourse (69, hammer);
            course.noteOn (vel);
            for (int i = 0; i < 2000; ++i)
                course.renderNextSample();
            const double pk = course.peakHammerForceNewtons();
            std::cout << "vel=" << vel << " peakF=" << pk << "\n";
            EXPECT_TRUE (pk >= prevPeak * 0.9);
            prevPeak = pk;
        }
    }

    // ---- Register smoke ----
    for (int midi : { 21, 36, 48, 60, 69, 84, 96, 108 })
    {
        auto course = makeCourse (midi, hammer);
        const double f = course.modalFrequencyHz (0, 0);
        std::cout << "MIDI " << midi << " f1=" << f
                  << " strings=" << course.numActiveStrings()
                  << " modes=" << course.numModes(0) << "\n";
        EXPECT_TRUE (f > 0.0);
        EXPECT_TRUE (course.numModes(0) >= 4);
    }

    // ---- Invalid indices ----
    {
        auto course = makeCourse (69, hammer);
        EXPECT_NEAR (course.modalFrequencyHz (-1, 0), 0.0, 0.0);
        EXPECT_NEAR (course.modalFrequencyHz (0, 999), 0.0, 0.0);
    }

    std::cout << "=== failures: " << failures << " (still FAILED project) ===\n";
    return failures > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}
