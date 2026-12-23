#pragma once

#include "PluginProcessor.h"
#include <juce_audio_utils/juce_audio_utils.h>

class MaqamAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit MaqamAudioProcessorEditor (MaqamAudioProcessor&);
    ~MaqamAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    MaqamAudioProcessor& processorRef;
    juce::ComboBox engineBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> engineAttachment;

    struct RotaryControl
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    std::vector<std::unique_ptr<RotaryControl>> knobs;
    juce::MidiKeyboardComponent keyboardComponent;

    void addKnob (const juce::String& paramId, const juce::String& text);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MaqamAudioProcessorEditor)
};
