/**
 * Offline single-note diagnostic.
 * NOT calibrated. NOT listening-approved.
 */

#include "physics/CoupledPianoCourse.h"
#include "physics/PianoScale.h"
#include "physics/Soundboard.h"

#include <algorithm>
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

int main (int argc, char** argv)
{
    const int midi = (argc > 1) ? std::atoi (argv[1]) : 69;
    const double vel = (argc > 2) ? std::atof (argv[2]) : 2.0;
    const double seconds = (argc > 3) ? std::atof (argv[3]) : 2.0;
    const int sr = 48000;

    std::array<StringPhysicalParams, CoupledPianoCourse::kMaxStrings> strings {};
    int n = 0;
    if (! PianoScale::fillCourseParams (midi, strings, n))
        return 1;

    HammerFeltParams hammer;
    hammer.massKg = PianoScale::hammerMassKg (midi);
    hammer.contactPositionRatio = PianoScale::contactPositionRatio (midi);

    CoupledPianoCourse course;
    if (! course.prepare (sr, strings, n, hammer))
        return 1;

    Soundboard board;
    if (! board.prepare (sr, 16))
        return 1;

    const double keyPos = (midi - 21) / 87.0;
    course.attachSoundboard (&board, keyPos);
    course.noteOn (vel);

    const int total = static_cast<int> (seconds * sr);
    std::vector<float> out (static_cast<size_t> (total), 0.0f);
    double peak = 0.0, sumSq = 0.0;
    double peakE = 0.0, peakBridge = 0.0;

    for (int i = 0; i < total; ++i)
    {
        if (i == static_cast<int> (0.7 * sr))
            course.noteOff();

        course.renderNextSample();
        board.renderNextSample();

        const double x = board.radiationProxy();
        out[static_cast<size_t> (i)] = static_cast<float> (x);
        peak = std::max (peak, std::abs (x));
        sumSq += x * x;
        peakE = std::max (peakE, course.storedEnergyJoules());
        peakBridge = std::max (peakBridge, std::abs (course.bridgeDisplacement()));
    }

    std::cout << "MIDI " << midi
              << " hammerMass " << hammer.massKg
              << " contactRatio " << hammer.contactPositionRatio
              << " peakF " << course.peakHammerForceNewtons()
              << " proxyPeak " << peak
              << " rms " << std::sqrt (sumSq / std::max (1, total))
              << " contact " << course.contactSampleCount()
              << " peakE " << peakE
              << " peakBridge " << peakBridge
              << " substeps " << course.internalSubsteps() << "\n";

    if (peak > 1e-12)
    {
        const float g = 0.5f / static_cast<float> (peak);
        for (float& s : out) s *= g;
    }

    writeWav16 ("diag_midi" + std::to_string (midi) + ".wav", out, sr);
    std::cout << "wrote diagnostic wav (NOT listening-approved)\n";
    return 0;
}
