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
    void processBlock (juce::AudioBuffer<double>&, juce::MidiBuffer&) override;
    bool supportsDoublePrecisionProcessing() const override { return true; }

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

    // Host sample rate is accepted in [44.1 kHz, 384 kHz] at prepareToPlay.
    // Bit depth preference (16/24/32) for host/device conversion metadata.
    void setPreferredBitDepth (BitDepth bits) noexcept { preferredBitDepth_ = bits; }
    BitDepth getPreferredBitDepth() const noexcept { return preferredBitDepth_; }
    double currentSampleRateHz() const noexcept { return currentSampleRate_; }

private:
    PianoEngine engine_;
    bool prepared_ { false };
    double currentSampleRate_ { kDefaultSampleRateHz };
    BitDepth preferredBitDepth_ { BitDepth::Bit32 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (bpbp1AudioProcessor)
};

} // namespace bpbp1
