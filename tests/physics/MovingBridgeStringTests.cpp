/**
 * Isolated MovingBridgeString smoke + energy diagnostic.
 * Explicit staggered scheme – energy not proven conserved.
 * Project verdict remains FAILED.
 */

#include "physics/MovingBridgeString.h"
#include <cmath>
#include <iostream>
#include <cstdlib>

using namespace gpupiano;

static int failures = 0;
#define EXPECT_TRUE(c) do { if (!(c)) { std::cerr << "FAIL " #c << "\n"; ++failures; } } while (0)

int main()
{
    std::cout << "=== MovingBridgeString isolated smoke ===\n";

    MovingBridgeString::Params p;
    p.numModes = 24;
    p.sigma0 = 0.0;
    p.sigma1 = 0.0;
    p.bridgeSigma = 0.0;

    MovingBridgeString s;
    EXPECT_TRUE (s.prepare (48000.0, p));
    s.setHammer (0.009, 2.0, 0.12);

    const double f1 = s.modalFrequencyHz (0);
    std::cout << "f1=" << f1 << " modes=" << s.numModes() << "\n";
    EXPECT_TRUE (f1 > 0.0);

    double peakE = 0.0;
    double eAfterContact = 0.0;
    double eMax = 0.0, eMin = 1e30;
    for (int i = 0; i < 10000; ++i)
    {
        s.renderSubstep (1.0 / 48000.0);
        const double e = s.storedEnergy();
        peakE = std::max (peakE, e);
        if (i == 200) eAfterContact = e;
        if (i >= 200)
        {
            eMax = std::max (eMax, e);
            eMin = std::min (eMin, e);
        }
        EXPECT_TRUE (std::isfinite (e));
        EXPECT_TRUE (std::isfinite (s.bridgeDisplacement()));
    }
    const double range = (eAfterContact > 1e-12) ? (eMax - eMin) / eAfterContact : 0.0;
    std::cout << "peakE=" << peakE
              << " finalE=" << s.storedEnergy()
              << " bridge=" << s.bridgeDisplacement()
              << " energyRelRange=" << range << "\n";
    EXPECT_TRUE (peakE > 0.0);
    EXPECT_TRUE (range < 2.0); // diagnostic only

    std::cout << "failures=" << failures << " (still FAILED project)\n";
    return failures > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}
