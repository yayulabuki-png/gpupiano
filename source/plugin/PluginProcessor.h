#pragma once

// JUCE AudioProcessor skeleton for GPUPiano.
// Only compiles when libs/JUCE is present.
// Project verdict remains FAILED until Gate F.

#if __has_include(<juce_audio_processors/juce_audio_processors.h>)

#include <juce_audio_processors/juce_audio_processors.h>
#include "physics/PianoEngine.h"

namespace gpupiano {

class GpuPianoAudioProcessor : public juce::AudioProcessor
{
public:
    GpuPianoAudioProcessor();
    ~GpuPianoAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "GPUPiano"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}

private:
    PianoEngine engine_;
    bool prepared_ { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GpuPianoAudioProcessor)
};

} // namespace gpupiano

#endif
