#if __has_include(<juce_audio_processors/juce_audio_processors.h>)

#include "plugin/PluginProcessor.h"

namespace gpupiano {

GpuPianoAudioProcessor::GpuPianoAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

void GpuPianoAudioProcessor::prepareToPlay (double sampleRate, int /*samplesPerBlock*/)
{
    prepared_ = engine_.prepare (sampleRate, 12);
}

void GpuPianoAudioProcessor::releaseResources()
{
    engine_.reset();
    prepared_ = false;
}

void GpuPianoAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                           juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    if (! prepared_)
        return;

    for (const auto metadata : midi)
    {
        const auto msg = metadata.getMessage();
        if (msg.isNoteOn())
            engine_.noteOn (msg.getNoteNumber(), msg.getFloatVelocity());
        else if (msg.isNoteOff())
            engine_.noteOff (msg.getNoteNumber());
    }

    const int n = buffer.getNumSamples();
    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;

    for (int i = 0; i < n; ++i)
    {
        const float s = static_cast<float> (engine_.renderNextSample());
        L[i] = s;
        if (R != nullptr)
            R[i] = s;
    }
}

juce::AudioProcessorEditor* GpuPianoAudioProcessor::createEditor()
{
    return new juce::GenericAudioProcessorEditor (*this);
}

} // namespace gpupiano

// JUCE factory
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new gpupiano::GpuPianoAudioProcessor();
}

#endif
