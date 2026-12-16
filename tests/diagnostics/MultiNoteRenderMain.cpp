/**
 * Offline multi-note diagnostic using PianoEngine.
 * NOT calibrated. NOT listening-approved. Project remains FAILED.
 */

#include "physics/PianoEngine.h"

#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <vector>
#include <string>

using namespace gpupiano;

static void writeWav16 (const std::string& path, const std::vector<float>& samples, int sampleRate)
{
    const int numSamples = static_cast<int> (samples.size());
    const int dataBytes = numSamples * 2;
    std::ofstream f (path, std::ios::binary);
    auto w16 = [&] (uint16_t v) { f.put (char (v & 0xff)); f.put (char ((v >> 8) & 0xff)); };
    auto w32 = [&] (uint32_t v) {
        f.put (char (v & 0xff)); f.put (char ((v >> 8) & 0xff));
        f.put (char ((v >> 16) & 0xff)); f.put (char ((v >> 24) & 0xff));
    };
    f.write ("RIFF", 4);
    w32 (36 + dataBytes);
    f.write ("WAVEfmt ", 8);
    w32 (16); w16 (1); w16 (1);
    w32 (sampleRate); w32 (sampleRate * 2); w16 (2); w16 (16);
    f.write ("data", 4);
    w32 (dataBytes);
    for (float x : samples)
    {
        x = std::clamp (x, -1.0f, 1.0f);
        int16_t s = static_cast<int16_t> (std::lrint (x * 32767.0f));
        w16 (static_cast<uint16_t> (s));
    }
}

int main()
{
    const int sr = 48000;
    const double seconds = 3.0;
    const int total = static_cast<int> (seconds * sr);

    PianoEngine engine;
    if (! engine.prepare (sr, 12))
    {
        std::cerr << "prepare failed\n";
        return 1;
    }

    // Simple C-major arpeggio + chord
    // t=0.0 C4, t=0.3 E4, t=0.6 G4, t=0.9 C5, hold, release at 2.0s
    struct Event { int sample; int midi; float vel; bool on; };
    const Event events[] = {
        { 0,           60, 0.8f, true  },
        { int(0.3*sr), 64, 0.7f, true  },
        { int(0.6*sr), 67, 0.7f, true  },
        { int(0.9*sr), 72, 0.75f, true },
        { int(2.0*sr), 60, 0.0f, false },
        { int(2.0*sr), 64, 0.0f, false },
        { int(2.0*sr), 67, 0.0f, false },
        { int(2.0*sr), 72, 0.0f, false },
    };
    const int numEvents = sizeof(events) / sizeof(events[0]);
    int nextEvent = 0;

    std::vector<float> out (static_cast<size_t>(total), 0.0f);
    double peak = 0.0, sumSq = 0.0, peakE = 0.0;

    for (int i = 0; i < total; ++i)
    {
        while (nextEvent < numEvents && events[nextEvent].sample <= i)
        {
            const auto& e = events[nextEvent];
            if (e.on)
                engine.noteOn (e.midi, e.vel);
            else
                engine.noteOff (e.midi);
            ++nextEvent;
        }

        const double x = engine.renderNextSample();
        out[static_cast<size_t>(i)] = static_cast<float>(x);
        peak = std::max (peak, std::abs(x));
        sumSq += x * x;
        peakE = std::max (peakE, engine.totalStoredEnergy());
    }

    std::cout << "multi-note peak=" << peak
              << " rms=" << std::sqrt(sumSq / total)
              << " peakE=" << peakE
              << " activeAtEnd=" << engine.activeVoiceCount() << "\n";

    if (peak > 1e-12)
    {
        const float g = 0.5f / static_cast<float>(peak);
        for (float& s : out) s *= g;
    }

    writeWav16 ("diag_multinote.wav", out, sr);
    std::cout << "wrote diag_multinote.wav (NOT listening-approved)\n";
    return 0;
}
