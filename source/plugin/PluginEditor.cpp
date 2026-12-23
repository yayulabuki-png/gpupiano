#include "plugin/PluginEditor.h"

namespace bpbp1 {
namespace {

const juce::Colour background    { 0xff10141c };
const juce::Colour surface       { 0xff1a2230 };
const juce::Colour surfaceRaised { 0xff222d3d };
const juce::Colour accent        { 0xffe6b85c };
const juce::Colour accentSoft    { 0xff7d6842 };
const juce::Colour textPrimary   { 0xfff3f0e9 };
const juce::Colour textSecondary { 0xffaab4c2 };
const juce::Colour border        { 0xff354255 };
const juce::Colour green         { 0xff89c6a5 };

void styleLabel (juce::Label& label, float size, juce::Colour colour, bool bold = false)
{
    label.setFont (juce::Font (size, bold ? juce::Font::bold : juce::Font::plain));
    label.setColour (juce::Label::textColourId, colour);
    label.setJustificationType (juce::Justification::centredLeft);
}

} // namespace

bpbp1LookAndFeel::bpbp1LookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, background);
    setColour (juce::Label::textColourId, textPrimary);
    setColour (juce::TextButton::buttonColourId, surfaceRaised);
    setColour (juce::TextButton::buttonOnColourId, accentSoft);
    setColour (juce::TextButton::textColourOffId, textSecondary);
    setColour (juce::TextButton::textColourOnId, textPrimary);
    setColour (juce::ComboBox::backgroundColourId, surfaceRaised);
    setColour (juce::ComboBox::textColourId, textPrimary);
    setColour (juce::ComboBox::outlineColourId, border);
    setColour (juce::ComboBox::arrowColourId, accent);
    setColour (juce::PopupMenu::backgroundColourId, surfaceRaised);
    setColour (juce::PopupMenu::textColourId, textPrimary);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accentSoft);
    setColour (juce::PopupMenu::highlightedTextColourId, textPrimary);
    setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xffeee9df));
    setColour (juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour (0xff252c38));
    setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colour (0xff7d8794));
    setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, juce::Colour (0x3373b6a1));
    setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, juce::Colour (0x66e6b85c));
    setColour (juce::MidiKeyboardComponent::textLabelColourId, juce::Colour (0xff47515e));
}

void bpbp1LookAndFeel::drawButtonBackground (juce::Graphics& g,
                                              juce::Button& button,
                                              const juce::Colour&,
                                              bool isHighlighted,
                                              bool isDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (1.0f);
    auto colour = button.findColour (button.getToggleState()
                                         ? juce::TextButton::buttonOnColourId
                                         : juce::TextButton::buttonColourId);
    if (isHighlighted)
        colour = colour.brighter (0.08f);
    if (isDown)
        colour = colour.darker (0.12f);

    g.setColour (colour);
    g.fillRoundedRectangle (bounds, 10.0f);
    if (button.getToggleState())
    {
        g.setColour (accent);
        g.fillRoundedRectangle (bounds.removeFromBottom (3.0f), 1.5f);
    }
}

bpbp1AudioProcessorEditor::bpbp1AudioProcessorEditor (bpbp1AudioProcessor& processor)
    : AudioProcessorEditor (&processor),
      processor_ (processor),
      keyboard_ (processor.getKeyboardState(), juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lookAndFeel_);
    setOpaque (true);
    setResizable (true, true);
    setResizeLimits (860, 560, 1480, 980);
    setSize (1120, 720);

    addAndMakeVisible (brandLabel_);
    addAndMakeVisible (productLabel_);
    addAndMakeVisible (modeBadge_);
    addAndMakeVisible (playTab_);
    addAndMakeVisible (audioTab_);
    addAndMakeVisible (pageTitle_);
    addAndMakeVisible (pageDescription_);
    addAndMakeVisible (voiceStat_);
    addAndMakeVisible (sampleRateStat_);
    addAndMakeVisible (bufferStat_);
    addAndMakeVisible (keyboardHint_);
    addAndMakeVisible (keyboard_);
    addAndMakeVisible (audioStatus_);
    addAndMakeVisible (audioHint_);
    addAndMakeVisible (hostAudioInfo_);

    brandLabel_.setText ("bpbp1", juce::dontSendNotification);
    styleLabel (brandLabel_, 31.0f, textPrimary, true);
    productLabel_.setText ("PHYSICAL MODELING PIANO", juce::dontSendNotification);
    styleLabel (productLabel_, 11.0f, textSecondary, true);

    modeBadge_.setJustificationType (juce::Justification::centred);
    modeBadge_.setColour (juce::Label::backgroundColourId, surfaceRaised);
    modeBadge_.setColour (juce::Label::outlineColourId, border);
    modeBadge_.setColour (juce::Label::textColourId, accent);
    modeBadge_.setFont (juce::Font (11.0f, juce::Font::bold));

    for (auto* button : { &playTab_, &audioTab_ })
    {
        button->setClickingTogglesState (true);
        button->setRadioGroupId (8101);
        button->setColour (juce::TextButton::buttonColourId, surface);
        button->setColour (juce::TextButton::buttonOnColourId, surfaceRaised);
        button->setColour (juce::TextButton::textColourOffId, textSecondary);
        button->setColour (juce::TextButton::textColourOnId, textPrimary);
    }
    playTab_.onClick = [this] { showPage (Page::instrument); };
    audioTab_.onClick = [this] { showPage (Page::audio); };

    styleLabel (pageTitle_, 25.0f, textPrimary, true);
    styleLabel (pageDescription_, 13.0f, textSecondary);
    styleLabel (voiceStat_, 12.0f, textPrimary, true);
    styleLabel (sampleRateStat_, 12.0f, textPrimary, true);
    styleLabel (bufferStat_, 12.0f, textPrimary, true);
    styleLabel (keyboardHint_, 11.0f, textSecondary);
    styleLabel (audioStatus_, 13.0f, green, true);
    styleLabel (audioHint_, 11.0f, textSecondary);
    styleLabel (hostAudioInfo_, 15.0f, textPrimary, true);

    keyboard_.setAvailableRange (21, 108);
    keyboard_.setKeyWidth (18.5f);
    keyboard_.setScrollButtonsVisible (true);
    keyboard_.setWantsKeyboardFocus (false);
    keyboardHint_.setText ("88 KEYS  •  CLICK TO PLAY  •  MIDI INPUT SUPPORTED",
                           juce::dontSendNotification);
    audioHint_.setText ("Driver rates are listed as reported; engine range is 44.1-384 kHz.",
                        juce::dontSendNotification);

    if (auto* standalone = juce::StandalonePluginHolder::getInstance())
    {
        audioDeviceManager_ = &standalone->deviceManager;
        audioDeviceSelector_ = std::make_unique<juce::AudioDeviceSelectorComponent> (
            *audioDeviceManager_,
            0, 0,       // no audio input is required by this instrument
            1, 2,       // mono or stereo output
            true,       // permit choosing an external MIDI input in standalone
            false,      // no MIDI output device is required
            false,      // display individual output channels
            false);     // keep device, sample-rate and buffer options visible
        audioDeviceSelector_->setItemHeight (36);
        audioSettingsViewport_.setScrollBarsShown (true, false);
        audioSettingsViewport_.setScrollBarThickness (10);
        audioSettingsViewport_.setViewedComponent (audioDeviceSelector_.get(), false);
        addAndMakeVisible (audioSettingsViewport_);
        modeBadge_.setText ("STANDALONE  •  DEVICE CONTROL", juce::dontSendNotification);
    }
    else
    {
        hostAudioInfo_.setText (
            "AUDIO DEVICE AND BUFFER ARE CONTROLLED BY YOUR PLUGIN HOST",
            juce::dontSendNotification);
        modeBadge_.setText ("VST3  •  HOST CONTROLLED", juce::dontSendNotification);
    }

    showPage (Page::instrument);
    refreshTelemetry();
    startTimerHz (5);
}

bpbp1AudioProcessorEditor::~bpbp1AudioProcessorEditor()
{
    stopTimer();
    audioSettingsViewport_.setViewedComponent (nullptr, false);
    setLookAndFeel (nullptr);
}

void bpbp1AudioProcessorEditor::showPage (Page page)
{
    activePage_ = page;
    const bool showingInstrument = (page == Page::instrument);

    playTab_.setToggleState (showingInstrument, juce::dontSendNotification);
    audioTab_.setToggleState (! showingInstrument, juce::dontSendNotification);

    pageTitle_.setText (showingInstrument
                            ? "A piano that starts with physics."
                            : "Audio setup",
                        juce::dontSendNotification);
    pageDescription_.setText (showingInstrument
                                  ? "Play the on-screen keys or connect your MIDI controller."
                                  : "Choose the driver, output device, sample rate and device-supported buffer size.",
                              juce::dontSendNotification);

    keyboard_.setVisible (showingInstrument);
    keyboardHint_.setVisible (showingInstrument);
    voiceStat_.setVisible (showingInstrument);
    sampleRateStat_.setVisible (showingInstrument);
    bufferStat_.setVisible (showingInstrument);

    audioStatus_.setVisible (! showingInstrument && audioDeviceManager_ != nullptr);
    audioHint_.setVisible (! showingInstrument && audioDeviceManager_ != nullptr);
    audioSettingsViewport_.setVisible (! showingInstrument && audioDeviceSelector_ != nullptr);

    hostAudioInfo_.setVisible (! showingInstrument && audioDeviceManager_ == nullptr);
    resized();
    repaint();
}

void bpbp1AudioProcessorEditor::timerCallback()
{
    refreshTelemetry();
}

void bpbp1AudioProcessorEditor::refreshTelemetry()
{
    const auto sampleRate = processor_.currentSampleRateHz();
    const auto blockSize = processor_.currentBlockSizeSamples();
    const auto voices = processor_.activeVoiceCount();

    voiceStat_.setText ("VOICES   " + juce::String (voices) + " / 256",
                        juce::dontSendNotification);
    sampleRateStat_.setText ("RATE   " + juce::String (sampleRate / 1000.0, 1) + " kHz",
                             juce::dontSendNotification);

    const auto blockMilliseconds = sampleRate > 0.0
                                       ? 1000.0 * static_cast<double> (blockSize) / sampleRate
                                       : 0.0;
    bufferStat_.setText ("BUFFER   " + juce::String (blockSize) + " samples  •  "
                             + juce::String (blockMilliseconds, 2) + " ms/block",
                         juce::dontSendNotification);

    if (audioDeviceManager_ != nullptr)
    {
        if (auto* device = audioDeviceManager_->getCurrentAudioDevice())
        {
            const auto deviceRate = device->getCurrentSampleRate();
            const auto deviceBuffer = device->getCurrentBufferSizeSamples();
            const auto blockMs = deviceRate > 0.0
                                     ? 1000.0 * static_cast<double> (deviceBuffer) / deviceRate
                                     : 0.0;
            audioStatus_.setText ("OUTPUT   " + device->getName()
                                      + "   •   " + juce::String (deviceRate / 1000.0, 1)
                                      + " kHz   •   " + juce::String (deviceBuffer)
                                      + " samples (" + juce::String (blockMs, 2) + " ms/block)",
                                  juce::dontSendNotification);
            audioHint_.setText (
                "Driver rates are listed as reported; engine supports 44.1-384 kHz. Smaller blocks leave less processing headroom.",
                juce::dontSendNotification);
        }
        else
        {
            audioStatus_.setText ("NO ACTIVE OUTPUT DEVICE", juce::dontSendNotification);
            audioHint_.setText (
                "Select an output below and use a 44.1-384 kHz rate. The standalone host saves this setup.",
                juce::dontSendNotification);
        }
    }
}

void bpbp1AudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (background);
    juce::ColourGradient glow (juce::Colour (0xff26384b), 0.0f, 0.0f,
                               background, static_cast<float> (getWidth()),
                               static_cast<float> (getHeight()), true);
    g.setGradientFill (glow);
    g.fillAll();

    auto header = getLocalBounds().toFloat().reduced (20.0f).removeFromTop (82.0f);
    g.setColour (surface.withAlpha (0.92f));
    g.fillRoundedRectangle (header, 16.0f);

    auto content = getLocalBounds().toFloat().reduced (20.0f);
    content.removeFromTop (228.0f);
    g.setColour (surface.withAlpha (0.94f));
    g.fillRoundedRectangle (content, 18.0f);
    g.setColour (border.withAlpha (0.8f));
    g.drawRoundedRectangle (content, 18.0f, 1.0f);

    if (activePage_ == Page::instrument)
    {
        auto stats = content.reduced (22.0f).removeFromTop (65.0f);
        const auto gap = 12.0f;
        const auto cardWidth = (stats.getWidth() - 2.0f * gap) / 3.0f;
        for (int i = 0; i < 3; ++i)
        {
            auto card = stats.withX (stats.getX() + i * (cardWidth + gap))
                              .withWidth (cardWidth);
            g.setColour (surfaceRaised);
            g.fillRoundedRectangle (card, 10.0f);
            g.setColour (border);
            g.drawRoundedRectangle (card, 10.0f, 1.0f);
        }
        g.setColour (accent);
        g.fillRoundedRectangle (content.getX() + 22.0f, content.getBottom() - 42.0f,
                                3.0f, 18.0f, 1.5f);
    }
    else if (audioDeviceSelector_ != nullptr)
    {
        auto panel = content.reduced (18.0f);
        g.setColour (surfaceRaised.withAlpha (0.8f));
        g.fillRoundedRectangle (panel, 12.0f);
    }
}

void bpbp1AudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (36, 28);
    auto header = area.removeFromTop (78);
    auto brandRow = header.removeFromTop (38);
    brandLabel_.setBounds (brandRow.removeFromLeft (170));
    modeBadge_.setBounds (brandRow.removeFromRight (244).reduced (4, 2));
    productLabel_.setBounds (header.removeFromTop (22));

    area.removeFromTop (10);
    auto navigation = area.removeFromTop (42);
    playTab_.setBounds (navigation.removeFromLeft (120));
    navigation.removeFromLeft (10);
    audioTab_.setBounds (navigation.removeFromLeft (140));

    area.removeFromTop (16);
    pageTitle_.setBounds (area.removeFromTop (36));
    pageDescription_.setBounds (area.removeFromTop (26));
    area.removeFromTop (12);

    auto content = area;
    if (activePage_ == Page::instrument)
    {
        auto stats = content.removeFromTop (64);
        const auto gap = 12;
        const auto width = (stats.getWidth() - 2 * gap) / 3;
        voiceStat_.setBounds (stats.removeFromLeft (width).reduced (12, 0));
        stats.removeFromLeft (gap);
        sampleRateStat_.setBounds (stats.removeFromLeft (width).reduced (12, 0));
        stats.removeFromLeft (gap);
        bufferStat_.setBounds (stats.reduced (12, 0));

        content.removeFromTop (14);
        keyboardHint_.setBounds (content.removeFromBottom (24));
        keyboard_.setBounds (content.reduced (4, 4));
    }
    else if (audioDeviceManager_ != nullptr)
    {
        audioStatus_.setBounds (content.removeFromTop (34));
        audioHint_.setBounds (content.removeFromTop (30));
        content.removeFromTop (8);
        if (audioDeviceSelector_ != nullptr)
            audioDeviceSelector_->setBounds (content.reduced (8, 4));
    }
    else
    {
        hostAudioInfo_.setBounds (content.removeFromTop (80));
    }
}

} // namespace bpbp1
