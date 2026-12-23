#include "PluginEditor.h"

MaqamAudioProcessorEditor::MaqamAudioProcessorEditor (MaqamAudioProcessor& p)
    : AudioProcessorEditor (&p),
      processorRef (p),
      keyboardComponent (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    const auto ink = juce::Colour (0xffe6e8ec);

    engineBox.addItemList ({ "Oud", "Qanun", "Saz", "Santur", "Ney", "Kamancheh", "Mizmar", "Tarab Lead" }, 1);
    engineBox.setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff1a1e26));
    engineBox.setColour (juce::ComboBox::textColourId, ink);
    engineBox.setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff2e3540));
    addAndMakeVisible (engineBox);
    engineAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "engine", engineBox);

    addKnob ("brightness", "Brightness");
    addKnob ("body", "Body");
    addKnob ("detune", "Course");
    addKnob ("pick", "Pick/Breath");
    addKnob ("attack", "Attack");
    addKnob ("decay", "Decay");
    addKnob ("sustain", "Sustain");
    addKnob ("release", "Release");
    addKnob ("vib_depth", "Vibrato");
    addKnob ("delay_mix", "Delay");
    addKnob ("reverb_mix", "Reverb");
    addKnob ("master", "Master");

    keyboardComponent.setAvailableRange (48, 72);
    addAndMakeVisible (keyboardComponent);
    setSize (860, 378);
}

void MaqamAudioProcessorEditor::addKnob (const juce::String& paramId, const juce::String& text)
{
    auto k = std::make_unique<RotaryControl>();
    k->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    k->slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffd4a04a));
    k->slider.setColour (juce::Slider::thumbColourId, juce::Colour (0xffe9c57b));
    k->slider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff2a303a));
    k->label.setText (text, juce::dontSendNotification);
    k->label.setJustificationType (juce::Justification::centred);
    k->label.setColour (juce::Label::textColourId, juce::Colour (0xffa6aeba));
    k->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processorRef.apvts, paramId, k->slider);
    addAndMakeVisible (k->slider);
    addAndMakeVisible (k->label);
    knobs.push_back (std::move (k));
}

void MaqamAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff12151a));
    g.setColour (juce::Colour (0xff242932));
    g.drawRect (getLocalBounds().reduced (1), 1);

    g.setColour (juce::Colour (0xffe9c57b));
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawText ("Maqam", 24, 14, 240, 28, juce::Justification::centredLeft);

    g.setColour (juce::Colour (0xff8c94a0));
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("Standard 12-TET Equal Temperament (No Microtonal Tuning)", 24, 248, 520, 20, juce::Justification::centredLeft);
}

void MaqamAudioProcessorEditor::resized()
{
    engineBox.setBounds (getWidth() - 210, 14, 186, 28);

    const int cols = 6;
    const int knobW = (getWidth() - 48) / cols;
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const int col = static_cast<int> (i) % cols;
        const int row = static_cast<int> (i) / cols;
        const int x = 24 + col * knobW;
        const int y = 58 + row * 90;
        knobs[i]->slider.setBounds (x + 12, y, knobW - 24, 64);
        knobs[i]->label.setBounds (x, y + 62, knobW, 20);
    }

    keyboardComponent.setBounds (24, 274, getWidth() - 48, 86);
}
