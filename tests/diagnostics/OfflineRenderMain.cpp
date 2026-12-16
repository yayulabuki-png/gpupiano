/**
 * Offline single-note diagnostic renderer.
 * Writes a minimal 16-bit mono WAV of bridge-drive proxy (NOT calibrated pressure).
 * For engineering inspection only. NOT a listening release.
 */

#include "physics/CoupledPianoCourse.h"
#include "physics/PianoScale.h"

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
    w32 (16);       // PCM chunk size
    w16 (1);        // PCM
    w16 (1);        // mono
    w32 (sampleRate);
    w32 (sampleRate * 2);
    w16 (2);        // block align
    w16 (16);       // bits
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
    {
        std::cerr << "No scale data for MIDI " << midi << "\n";
        return 1;
    }

    HammerFeltParams hammer;
    CoupledPianoCourse course;
    if (! course.prepare (sr, strings, n, hammer))
    {
        std::cerr << "prepare failed\n";
        return 1;
    }

    course.noteOn (vel);

    const int total = static_cast<int> (seconds * sr);
    std::vector<float> out (static_cast<size_t> (total), 0.0f);
    double peak = 0.0;
    double sumSq = 0.0;

    for (int i = 0; i < total; ++i)
    {
        if (i == static_cast<int> (0.8 * sr))
            course.noteOff();

        course.renderNextSample();
        // Diagnostic proxy only — NOT acoustic pressure
        const double x = course.bridgeDriveForceNewtons() * 0.02;
        out[static_cast<size_t> (i)] = static_cast<float> (x);
        peak = std::max (peak, std::abs (x));
        sumSq += x * x;
    }

    const double rms = std::sqrt (sumSq / total);
    std::cout << "MIDI " << midi << " vel " << vel << "s " << seconds << "\n";
    std::cout << "peakForce " << course.peakHammerForceNewtons() << " N\n";
    std::cout << "proxy peak " << peak << "  rms " << rms << "\n";
    std::cout << "contact samples " << course.contactSampleCount() << "\n";
    std::cout << "final energy " << course.storedEnergyJoules() << " J\n";

    // Normalize diagnostic waveform to ~-6 dBFS for inspection convenience
    if (peak > 1e-12)
    {
        const float g = 0.5f / static_cast<float> (peak);
        for (float& s : out) s *= g;
    }

    const std::string path = "diag_midi" + std::to_string (midi) + ".wav";
    writeWav16 (path, out, sr);
    std::cout << "wrote " << path << " (diagnostic proxy only, NOT approved for listening)\n";
    return 0;
}
