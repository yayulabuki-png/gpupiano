/**
 * PianoEngine multi-voice smoke + 256-poly premise checks.
 * PROVISIONAL. Project remains FAILED.
 */

#include "physics/PianoEngine.h"
#include <cmath>
#include <iostream>
#include <cstdlib>

using namespace bpbp1;

static int failures = 0;
#define EXPECT_TRUE(c) do { if (!(c)) { std::cerr << "FAIL " #c << "\n"; ++failures; } } while (0)

int main()
{
    std::cout << "=== PianoEngine multi-voice smoke (256-poly premise) ===\n";

    EXPECT_TRUE (PianoEngine::designMaxVoices() == 256);

    PianoEngine eng;
    EXPECT_TRUE (eng.prepare (48000.0, 256));
    EXPECT_TRUE (eng.maxVoices() == 256);

    eng.noteOn (60, 0.8f);
    eng.noteOn (64, 0.7f);
    eng.noteOn (67, 0.7f);

    double peak = 0.0, peakE = 0.0;
    for (int i = 0; i < 4800; ++i)
    {
        const double x = eng.renderNextSample();
        peak = std::max (peak, std::abs(x));
        peakE = std::max (peakE, eng.totalStoredEnergy());
        EXPECT_TRUE (std::isfinite (x));
        EXPECT_TRUE (std::isfinite (eng.totalStoredEnergy()));
    }

    std::cout << "active=" << eng.activeVoiceCount()
              << " peak=" << peak
              << " peakE=" << peakE << "\n";

    EXPECT_TRUE (eng.activeVoiceCount() >= 1);
    EXPECT_TRUE (peakE > 0.0);

    // Fill many voices (chromatic burst) — exercises 256 pool + steal path
    for (int midi = 21; midi <= 108; ++midi)
        eng.noteOn (midi, 0.5f);

    EXPECT_TRUE (eng.activeVoiceCount() <= 256);
    EXPECT_TRUE (eng.activeVoiceCount() >= 1);
    std::cout << "after 88 noteOns active=" << eng.activeVoiceCount() << "\n";

    for (int i = 0; i < 2000; ++i)
    {
        const double x = eng.renderNextSample();
        EXPECT_TRUE (std::isfinite (x));
    }

    eng.noteOff (60);
    eng.noteOff (64);
    eng.noteOff (67);

    for (int i = 0; i < 48000; ++i)
        eng.renderNextSample();

    std::cout << "after partial release active=" << eng.activeVoiceCount() << "\n";

    std::cout << "failures=" << failures << " (still FAILED project)\n";
    return failures > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}
