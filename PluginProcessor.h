#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <vector>

class MaqamAudioProcessor : public juce::AudioProcessor
{
public:
    MaqamAudioProcessor();
    ~MaqamAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    struct Voice
    {
        bool active = false;
        int midiNote = -1;
        float velocity = 0.8f;
        float phase = 0.0f;
        float phase2 = 0.0f;
        float vibratoPhase = 0.0f;
        float ageSeconds = 0.0f;
        float targetFreq = 440.0f;
        float currentFreq = 440.0f;
        std::vector<float> ksBuffer;
        size_t ksPos = 0;
        float ksPrev = 0.0f;
        juce::ADSR env;
    };

    static constexpr int kMaxVoices = 12;
    std::array<Voice, kMaxVoices> voices;
    double currentSampleRate = 44100.0;
    float pitchBendSemitones = 0.0f;
    float modWheel = 0.0f;
    juce::Random rng;

    // Stereo feedback delay buffer
    std::vector<float> delayLineL;
    std::vector<float> delayLineR;
    size_t delayWritePos = 0;

    juce::dsp::StateVariableTPTFilter<float> toneFilterL;
    juce::dsp::StateVariableTPTFilter<float> toneFilterR;
    juce::dsp::Reverb reverb;

    void startVoice (int midiNote, float velocity);
    void stopVoice (int midiNote);
    float midiToMicroFreq (int midiNote) const;
    float renderVoiceSample (Voice& v, int engineId, float brightness, float body,
                             float detune, float pickOrBreath, float vibRate,
                             float vibDepth, float vibDelay, float glideSec);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MaqamAudioProcessor)
};
