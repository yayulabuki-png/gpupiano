#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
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

    juce::MidiKeyboardState& getKeyboardState() noexcept { return keyboardState_; }
    int activeVoiceCount() const noexcept { return activeVoiceCount_.load (std::memory_order_relaxed); }
    int currentBlockSizeSamples() const noexcept { return currentBlockSize_.load (std::memory_order_relaxed); }
    double currentSampleRateHz() const noexcept { return currentSampleRate_.load (std::memory_order_relaxed); }

    void setPreferredBitDepth (BitDepth bits) noexcept { preferredBitDepth_ = bits; }
    BitDepth getPreferredBitDepth() const noexcept { return preferredBitDepth_; }

private:
    PianoEngine engine_;
    juce::MidiKeyboardState keyboardState_;
    bool prepared_ { false };
    std::atomic<double> currentSampleRate_ { kDefaultSampleRateHz };
    std::atomic<int> currentBlockSize_ { 0 };
    std::atomic<int> activeVoiceCount_ { 0 };
    BitDepth preferredBitDepth_ { BitDepth::Bit32 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (bpbp1AudioProcessor)
};

} // namespace bpbp1
