/**
 * Gate A / early Gate B / early Gate C regressions.
 * PROVISIONAL. Project verdict remains FAILED.
 */

#include "physics/CoupledPianoCourse.h"
#include "physics/PianoScale.h"

#include <cmath>
#include <iostream>
#include <cstdlib>

using namespace bpbp1;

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
    PianoScale::fillHammerParams (69, hammer);

    {
        auto course = makeCourse (69, hammer);
        const double f1 = course.modalFrequencyHz (0, 0);
        const double f2 = course.modalFrequencyHz (0, 1);
        const double f3 = course.modalFrequencyHz (0, 2);
        std::cout << "A4 f1=" << f1 << " f2=" << f2 << " f3=" << f3
                  << " modes=" << course.numModes(0)
                  << " substeps=" << course.internalSubsteps() << "\n";
        EXPECT_TRUE (f1 > 350.0 && f1 < 520.0);
        EXPECT_TRUE (f2 > f1 && f3 > f2);
        if (f1 > 0.0)
        {
            const double B2 = f2 / (2.0 * f1);
            const double B3 = f3 / (3.0 * f1);
            std::cout << "inharm B2=" << B2 << " B3=" << B3 << "\n";
            EXPECT_TRUE (B2 > 1.0);
            EXPECT_TRUE (B3 > 1.0);
            EXPECT_TRUE (B3 >= B2 * 0.98); // higher partials at least as stretched
        }
    }

    {
        auto course = makeCourse (69, hammer);
        course.noteOn (2.2);
        double peakE = 0.0;
        double peakBridge = 0.0;
        int contactInWindow = 0;
        for (int i = 0; i < 4800; ++i)
        {
            course.renderNextSample();
            peakE = std::max (peakE, course.storedEnergyJoules());
            peakBridge = std::max (peakBridge, std::abs (course.bridgeDisplacement()));
            EXPECT_TRUE (std::isfinite (course.storedEnergyJoules()));
            EXPECT_TRUE (std::isfinite (course.hammerForceNewtons()));
            EXPECT_TRUE (std::isfinite (course.bridgeDisplacement()));
            if (i < 480 && course.hammerForceNewtons() > 1e-6)
                ++contactInWindow;
        }
        const double hWork = course.cumulativeHammerWork();
        const double bWork = course.cumulativeBridgeWork();
        std::cout << "peakE=" << peakE
                  << " peakF=" << course.peakHammerForceNewtons()
                  << " contactIn10ms=" << contactInWindow
                  << " peakBridge=" << peakBridge
                  << " bridgeWork=" << bWork
                  << " hammerWork=" << hWork << "\n";
        EXPECT_TRUE (std::isfinite (hWork));
        EXPECT_TRUE (peakE > 0.0);
        EXPECT_TRUE (course.peakHammerForceNewtons() > 0.0);
        EXPECT_TRUE (contactInWindow > 5);
        EXPECT_TRUE (contactInWindow < 480);
        EXPECT_TRUE (std::isfinite (bWork));
        // Hammer work should be order-of-magnitude related to stored energy (Gate C probe)
        if (hWork > 1e-9)
            EXPECT_TRUE (peakE < hWork * 20.0 + 1e-6);
        // Gate B probe: hammer-string contact typically ~0.5–4 ms
        const double tContact = course.contactDurationSeconds();
        std::cout << "contactDurationSec=" << tContact << "\n";
        EXPECT_TRUE (tContact > 0.0003);
        EXPECT_TRUE (tContact < 0.010);
    }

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
            if (i == 120) e0 = e;
            if (i >= 120)
            {
                eMax = std::max (eMax, e);
                eMin = std::min (eMin, e);
            }
            EXPECT_TRUE (std::isfinite (e));
        }
        const double range = (e0 > 1e-12) ? (eMax - eMin) / e0 : 0.0;
        std::cout << "lossless energy relative range (after contact) = " << range << "\n";
        EXPECT_TRUE (range < 0.25); // Gate C energy drift probe
    }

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
        EXPECT_TRUE (eLoss <= eCons * 1.25 + 1e-9);
    }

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
            EXPECT_TRUE (pk >= prevPeak * 0.85);
            prevPeak = pk;
        }
    }

    // Register peak-force sanity at fixed hammer speed (treble must stay bounded)
    {
        for (int midi : { 60, 69, 84, 96, 108 })
        {
            HammerFeltParams hReg;
            PianoScale::fillHammerParams (midi, hReg);
            auto course = makeCourse (midi, hReg);
            course.noteOn (2.0);
            for (int i = 0; i < 2000; ++i)
                course.renderNextSample();
            const double pk = course.peakHammerForceNewtons();
            std::cout << "regPeakF midi=" << midi << " peakF=" << pk
                      << " substeps=" << course.internalSubsteps() << "\n";
            EXPECT_TRUE (std::isfinite (pk));
            EXPECT_TRUE (pk > 1.0);
            EXPECT_TRUE (pk < 500.0);
        }
    }

    for (int midi : { 21, 36, 48, 60, 69, 84, 96, 108 })
    {
        HammerFeltParams hReg;
        PianoScale::fillHammerParams (midi, hReg);
        auto course = makeCourse (midi, hReg);
        // ET check on centre string of the course (outer strings carry unison detune)
        const int nStr = course.numActiveStrings();
        const int centre = (nStr >= 3) ? 1 : 0;
        const double f = course.modalFrequencyHz (centre, 0);
        const double et = 440.0 * std::pow (2.0, (midi - 69) / 12.0);
        const double cents = (f > 0.0 && et > 0.0) ? 1200.0 * std::log2 (f / et) : 0.0;
        std::cout << "MIDI " << midi << " f1=" << f
                  << " ET=" << et
                  << " cents=" << cents
                  << " strings=" << nStr
                  << " modes=" << course.numModes(centre) << "\n";
        EXPECT_TRUE (f > 0.0);
        EXPECT_TRUE (course.numModes(centre) >= 4 || midi >= 100); // extreme treble may truncate modes
        EXPECT_TRUE (course.numModes(centre) >= 2);
        EXPECT_TRUE (cents > -15.0 && cents < 15.0); // after stiff-f1 tension retune
    }

    // Treble contact duration bound
    {
        for (int midi : { 84, 96, 108 })
        {
            HammerFeltParams hReg;
            PianoScale::fillHammerParams (midi, hReg);
            auto course = makeCourse (midi, hReg);
            course.noteOn (1.8);
            for (int i = 0; i < 3000; ++i)
                course.renderNextSample();
            const double tC = course.contactDurationSeconds();
            std::cout << "tContact midi=" << midi << " sec=" << tC
                      << " peakF=" << course.peakHammerForceNewtons() << "\n";
            EXPECT_TRUE (std::isfinite (tC));
            EXPECT_TRUE (tC > 0.0002);
            EXPECT_TRUE (tC < 0.012);
        }
    }

    {
        auto course = makeCourse (69, hammer);
        EXPECT_NEAR (course.modalFrequencyHz (-1, 0), 0.0, 0.0);
        EXPECT_NEAR (course.modalFrequencyHz (0, 999), 0.0, 0.0);
    }

    std::cout << "=== failures: " << failures << " (still FAILED project) ===\n";
    return failures > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}
