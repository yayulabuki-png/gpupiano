/**
 * Isolated MovingBridgeString smoke test.
 * Not production. Energy scheme is explicit staggered – not yet proven.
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
    for (int i = 0; i < 10000; ++i)
    {
        s.renderSubstep (1.0 / 48000.0);
        const double e = s.storedEnergy();
        peakE = std::max (peakE, e);
        EXPECT_TRUE (std::isfinite (e));
        EXPECT_TRUE (std::isfinite (s.bridgeDisplacement()));
    }
    std::cout << "peakE=" << peakE
              << " finalE=" << s.storedEnergy()
              << " bridge=" << s.bridgeDisplacement() << "\n";
    EXPECT_TRUE (peakE > 0.0);

    std::cout << "failures=" << failures << " (still FAILED project)\n";
    return failures > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}
