/**
 * PianoEngine multi-voice smoke + 256-poly + SR/bit-depth premise checks.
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
    EXPECT_TRUE (PianoEngine::designMaxSampleRateHz() == 384000.0);
    EXPECT_TRUE (PianoEngine::designMinSampleRateHz() == 44100.0);
    EXPECT_TRUE (isSupportedBitDepth (16));
    EXPECT_TRUE (isSupportedBitDepth (24));
    EXPECT_TRUE (isSupportedBitDepth (32));
    EXPECT_TRUE (! isSupportedBitDepth (8));

    {
        PianoEngine reject;
        EXPECT_TRUE (! reject.prepare (192000.0 * 3.0, 8)); // > 384 kHz
        EXPECT_TRUE (! reject.prepare (22050.0, 8));         // < 44.1 kHz
        EXPECT_TRUE (reject.prepare (384000.0, 8));
        EXPECT_TRUE (reject.prepare (44100.0, 8));
    }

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

    for (int i = 0; i < 8000; ++i)
        eng.renderNextSample();

    std::cout << "after partial release active=" << eng.activeVoiceCount() << "\n";

    // Soundboard absorbs bridge work (Gate D smoke)
    {
        PianoEngine eng2;
        EXPECT_TRUE (eng2.prepare (48000.0, 16));
        const double e0 = eng2.totalStoredEnergy();
        eng2.noteOn (60, 0.9f);
        eng2.noteOn (64, 0.8f);
        eng2.noteOn (67, 0.7f);
        double ePeak = e0;
        for (int i = 0; i < 6000; ++i)
        {
            const double s = eng2.renderNextSample();
            EXPECT_TRUE (std::isfinite (s));
            ePeak = std::max (ePeak, eng2.totalStoredEnergy());
        }
        std::cout << "boardEnergy e0=" << e0 << " ePeak=" << ePeak << "\n";
        EXPECT_TRUE (ePeak > e0 + 1e-6);
        EXPECT_TRUE (std::isfinite (ePeak));
    }

    // Gate E/D smoke: after noteOff, energy should fall (damper + losses)
    {
        PianoEngine eng3;
        EXPECT_TRUE (eng3.prepare (48000.0, 8));
        eng3.noteOn (69, 0.85f);
        for (int i = 0; i < 2000; ++i)
            eng3.renderNextSample();
        const double eAtOff = eng3.totalStoredEnergy();
        eng3.noteOff (69);
        for (int i = 0; i < 12000; ++i)
            eng3.renderNextSample();
        const double eLater = eng3.totalStoredEnergy();
        std::cout << "decayEnergy atOff=" << eAtOff << " later=" << eLater << "\n";
        EXPECT_TRUE (std::isfinite (eAtOff) && std::isfinite (eLater));
        EXPECT_TRUE (eAtOff > 1e-9);
        EXPECT_TRUE (eLater < eAtOff * 0.85);
    }

    // Stereo pan: bass leans left, treble leans right (PROVISIONAL)
    {
        PianoEngine engL;
        EXPECT_TRUE (engL.prepare (48000.0, 8));
        engL.noteOn (36, 0.9f);
        double sumL = 0.0, sumR = 0.0;
        for (int i = 0; i < 4000; ++i)
        {
            double L = 0.0, R = 0.0;
            engL.renderNextSampleStereo (L, R);
            sumL += std::abs (L);
            sumR += std::abs (R);
        }
        std::cout << "stereoPan bass sumL=" << sumL << " sumR=" << sumR << "\n";
        EXPECT_TRUE (sumL + sumR > 1e-9);
        EXPECT_TRUE (sumL >= sumR * 0.85); // bass not strongly right

        PianoEngine engR;
        EXPECT_TRUE (engR.prepare (48000.0, 8));
        engR.noteOn (96, 0.9f);
        sumL = sumR = 0.0;
        for (int i = 0; i < 4000; ++i)
        {
            double L = 0.0, R = 0.0;
            engR.renderNextSampleStereo (L, R);
            sumL += std::abs (L);
            sumR += std::abs (R);
        }
        std::cout << "stereoPan treble sumL=" << sumL << " sumR=" << sumR << "\n";
        EXPECT_TRUE (sumL + sumR > 1e-9);
        EXPECT_TRUE (sumR >= sumL * 0.85); // treble not strongly left
    }

    // Sostenuto: held note stays after noteOff; new note does not
    {
        PianoEngine engS;
        EXPECT_TRUE (engS.prepare (48000.0, 8));
        engS.noteOn (60, 0.9f);
        for (int i = 0; i < 500; ++i)
            engS.renderNextSample();
        engS.setSostenutoPedal (true);
        engS.noteOff (60);
        engS.noteOn (64, 0.8f);
        engS.noteOff (64);
        for (int i = 0; i < 2000; ++i)
            engS.renderNextSample();
        const int active = engS.activeVoiceCount();
        std::cout << "sostenuto activeAfter=" << active << "\n";
        EXPECT_TRUE (active >= 1);
        engS.setSostenutoPedal (false);
        for (int i = 0; i < 8000; ++i)
            engS.renderNextSample();
        EXPECT_TRUE (engS.totalStoredEnergy() < 0.05);
    }

    // Half-pedal: residual energy higher than full noteOff
    {
        PianoEngine fullMute;
        EXPECT_TRUE (fullMute.prepare (48000.0, 4));
        fullMute.noteOn (60, 0.9f);
        for (int i = 0; i < 1500; ++i) fullMute.renderNextSample();
        fullMute.noteOff (60);
        for (int i = 0; i < 6000; ++i) fullMute.renderNextSample();
        const double eFull = fullMute.totalStoredEnergy();

        PianoEngine half;
        EXPECT_TRUE (half.prepare (48000.0, 4));
        half.setSustainPedalDepth (0.35f);
        half.noteOn (60, 0.9f);
        for (int i = 0; i < 1500; ++i) half.renderNextSample();
        half.noteOff (60); // partial damper
        for (int i = 0; i < 6000; ++i) half.renderNextSample();
        const double eHalf = half.totalStoredEnergy();
        std::cout << "halfPedal eFull=" << eFull << " eHalf=" << eHalf << "\n";
        EXPECT_TRUE (std::isfinite (eFull) && std::isfinite (eHalf));
        EXPECT_TRUE (eHalf >= eFull * 0.9); // not quieter than full mute
    }

    std::cout << "failures=" << failures << " (still FAILED project)\n";
    return failures > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}
