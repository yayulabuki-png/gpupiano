#pragma once

#include "plugin/PluginProcessor.h"
#include <juce_audio_utils/juce_audio_utils.h>

#if defined(JucePlugin_Build_Standalone) && JucePlugin_Build_Standalone
 #include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
#endif

namespace bpbp1 {

class bpbp1LookAndFeel final : public juce::LookAndFeel_V4
{
public:
    bpbp1LookAndFeel();
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool isHighlighted, bool isDown) override;
};

class bpbp1AudioProcessorEditor final : public juce::AudioProcessorEditor,
                                        private juce::Timer
{
public:
    explicit bpbp1AudioProcessorEditor (bpbp1AudioProcessor&);
    ~bpbp1AudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    enum class Page { instrument, audio };

    void showPage (Page);
    void timerCallback() override;
    void refreshTelemetry();

    bpbp1AudioProcessor& processor_;
    bpbp1LookAndFeel lookAndFeel_;

    juce::Label brandLabel_;
    juce::Label productLabel_;
    juce::Label modeBadge_;
    juce::TextButton playTab_ { "PLAY" };
    juce::TextButton audioTab_ { "AUDIO I/O" };

    juce::Label pageTitle_;
    juce::Label pageDescription_;
    juce::Label voiceStat_;
    juce::Label sampleRateStat_;
    juce::Label bufferStat_;
    juce::Label keyboardHint_;
    juce::MidiKeyboardComponent keyboard_;

    juce::Label audioStatus_;
    juce::Label audioHint_;
    juce::Label hostAudioInfo_;
    std::unique_ptr<juce::AudioDeviceSelectorComponent> audioDeviceSelector_;
    juce::AudioDeviceManager* audioDeviceManager_ { nullptr };

    Page activePage_ { Page::instrument };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (bpbp1AudioProcessorEditor)
};

} // namespace bpbp1
