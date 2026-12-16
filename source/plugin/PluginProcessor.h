#pragma once

// JUCE AudioProcessor skeleton for bpbp1.
// Compiled only when juce_add_plugin target is enabled.
// Project verdict remains FAILED until Gate F.

#include <juce_audio_processors/juce_audio_processors.h>
#include "physics/PianoEngine.h"

namespace bpbp1 {

class bpbp1AudioProcessor : public juce::AudioProcessor
{
public:
    bpbp1AudioProcessor();
    ~bpbp1AudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "bpbp1"; }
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

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override
    {
        if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
         && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
            return false;
        return true;
    }

private:
    PianoEngine engine_;
    bool prepared_ { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (bpbp1AudioProcessor)
};

} // namespace bpbp1
