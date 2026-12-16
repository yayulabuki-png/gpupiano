/**
 * Offline chromatic sweep A0–C8 via PianoEngine.
 * Each note ~0.4 s, velocity 0.75. NOT listening-approved.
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
    const int noteSamples = static_cast<int> (0.4 * sr);
    const int releaseLead = static_cast<int> (0.25 * sr);

    PianoEngine eng;
    if (! eng.prepare (sr, 4))
        return 1;

    std::vector<float> out;
    out.reserve (static_cast<size_t> (88 * noteSamples));

    double globalPeak = 0.0;

    for (int midi = 21; midi <= 108; ++midi)
    {
        eng.noteOn (midi, 0.75f);
        for (int i = 0; i < noteSamples; ++i)
        {
            if (i == releaseLead)
                eng.noteOff (midi);
            const double x = eng.renderNextSample();
            out.push_back (static_cast<float> (x));
            globalPeak = std::max (globalPeak, std::abs (x));
        }
        // drain residual briefly
        for (int i = 0; i < static_cast<int>(0.05 * sr); ++i)
            eng.renderNextSample();
    }

    std::cout << "chromatic sweep notes=88 peak=" << globalPeak << " samples=" << out.size() << "\n";

    if (globalPeak > 1e-12)
    {
        const float g = 0.45f / static_cast<float> (globalPeak);
        for (float& s : out) s *= g;
    }

    writeWav16 ("diag_chromatic.wav", out, sr);
    std::cout << "wrote diag_chromatic.wav (NOT listening-approved)\n";
    return 0;
}
