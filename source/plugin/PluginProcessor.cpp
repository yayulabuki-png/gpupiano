#include "plugin/PluginProcessor.h"

namespace bpbp1 {

bpbp1AudioProcessor::bpbp1AudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

void bpbp1AudioProcessor::prepareToPlay (double sampleRate, int /*samplesPerBlock*/)
{
    // Design premises: 256 voices; sample rate up to 384 kHz (44.1–384 kHz)
    currentSampleRate_ = sampleRate;
    prepared_ = engine_.prepare (sampleRate, 256);
}

void bpbp1AudioProcessor::releaseResources()
{
    engine_.reset();
    prepared_ = false;
}

void bpbp1AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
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

void bpbp1AudioProcessor::processBlock (juce::AudioBuffer<double>& buffer,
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
    double* L = buffer.getWritePointer (0);
    double* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;

    for (int i = 0; i < n; ++i)
    {
        const double s = engine_.renderNextSample();
        L[i] = s;
        if (R != nullptr)
            R[i] = s;
    }
}

juce::AudioProcessorEditor* bpbp1AudioProcessor::createEditor()
{
    return new juce::GenericAudioProcessorEditor (*this);
}

} // namespace bpbp1

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new bpbp1::bpbp1AudioProcessor();
}
