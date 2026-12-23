#include "plugin/PluginProcessor.h"
#include "plugin/PluginEditor.h"
#include "physics/PianoScale.h"
#include <algorithm>

namespace bpbp1 {

bpbp1AudioProcessor::bpbp1AudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

void bpbp1AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate_.store (sampleRate, std::memory_order_relaxed);
    currentBlockSize_.store (samplesPerBlock, std::memory_order_relaxed);
    prepared_ = engine_.prepare (sampleRate, 256);
    activeVoiceCount_.store (0, std::memory_order_relaxed);
}

void bpbp1AudioProcessor::releaseResources()
{
    engine_.reset();
    prepared_ = false;
    activeVoiceCount_.store (0, std::memory_order_relaxed);
}

namespace {

template <typename Sample>
void processBlockImpl (PianoEngine& engine,
                       juce::MidiKeyboardState& keyboardState,
                       juce::AudioBuffer<Sample>& buffer,
                       juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    const int n = buffer.getNumSamples();
    keyboardState.processNextMidiBuffer (midi, 0, n, true);

    Sample* L = buffer.getWritePointer (0);
    Sample* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;

    int cursor = 0;
    for (const auto metadata : midi)
    {
        const int pos = std::clamp (metadata.samplePosition, 0, n);
        while (cursor < pos)
        {
            double sL = 0.0, sR = 0.0;
            engine.renderNextSampleStereo (sL, sR);
            L[cursor] = static_cast<Sample> (sL);
            if (R != nullptr)
                R[cursor] = static_cast<Sample> (sR);
            else
                L[cursor] = static_cast<Sample> (0.5 * (sL + sR));
            ++cursor;
        }

        const auto msg = metadata.getMessage();
        if (msg.isNoteOn())
            engine.noteOn (msg.getNoteNumber(), msg.getFloatVelocity());
        else if (msg.isNoteOff())
            engine.noteOff (msg.getNoteNumber());
        else if (msg.isController() && msg.getControllerNumber() == 64)
            engine.setSustainPedalDepth (msg.getControllerValue() / 127.0f);
        else if (msg.isController() && msg.getControllerNumber() == 66)
            engine.setSostenutoPedal (msg.getControllerValue() >= 64);
        else if (msg.isController() && msg.getControllerNumber() == 67)
            engine.setSoftPedalDepth (msg.getControllerValue() / 127.0f);
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            engine.setSustainPedal (false);
            for (int m = PianoScale::kLowestMidi; m <= PianoScale::kHighestMidi; ++m)
                engine.noteOff (m);
        }
    }

    while (cursor < n)
    {
        double sL = 0.0, sR = 0.0;
        engine.renderNextSampleStereo (sL, sR);
        L[cursor] = static_cast<Sample> (sL);
        if (R != nullptr)
            R[cursor] = static_cast<Sample> (sR);
        else
            L[cursor] = static_cast<Sample> (0.5 * (sL + sR));
        ++cursor;
    }
}

} // namespace

void bpbp1AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                        juce::MidiBuffer& midi)
{
    if (! prepared_)
    {
        buffer.clear();
        return;
    }
    processBlockImpl (engine_, keyboardState_, buffer, midi);
    activeVoiceCount_.store (engine_.activeVoiceCount(), std::memory_order_relaxed);
}

void bpbp1AudioProcessor::processBlock (juce::AudioBuffer<double>& buffer,
                                         juce::MidiBuffer& midi)
{
    if (! prepared_)
    {
        buffer.clear();
        return;
    }
    processBlockImpl (engine_, keyboardState_, buffer, midi);
    activeVoiceCount_.store (engine_.activeVoiceCount(), std::memory_order_relaxed);
}

juce::AudioProcessorEditor* bpbp1AudioProcessor::createEditor()
{
    return new bpbp1AudioProcessorEditor (*this);
}

} // namespace bpbp1

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new bpbp1::bpbp1AudioProcessor();
}
