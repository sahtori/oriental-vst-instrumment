#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <algorithm>

namespace
{
    constexpr float kTwoPi = 6.28318530717958647692f;
}

MaqamAudioProcessor::MaqamAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout MaqamAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        "engine", "Engine",
        juce::StringArray { "Oud", "Qanun", "Saz", "Santur", "Ney", "Kamancheh", "Mizmar", "Tarab Lead" },
        0));

    params.push_back (std::make_unique<juce::AudioParameterFloat> ("attack", "Attack", juce::NormalisableRange<float> (0.002f, 0.8f, 0.001f, 0.45f), 0.008f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("decay", "Decay", juce::NormalisableRange<float> (0.05f, 3.5f, 0.01f, 0.55f), 1.8f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("sustain", "Sustain", 0.0f, 1.0f, 0.18f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("release", "Release", juce::NormalisableRange<float> (0.05f, 3.5f, 0.01f, 0.55f), 0.9f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> ("brightness", "Brightness", 0.0f, 1.0f, 0.36f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("body", "Body Resonance", 0.0f, 1.0f, 0.9f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("detune", "Course Detune", 0.0f, 1.0f, 0.2f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("pick", "Pick / Breath", 0.0f, 1.0f, 0.4f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("glide", "Glide", 0.0f, 0.35f, 0.055f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("vib_rate", "Vibrato Rate", 1.5f, 9.5f, 4.8f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("vib_depth", "Vibrato Depth", 0.0f, 1.0f, 0.18f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("vib_delay", "Vibrato Delay", 0.0f, 0.8f, 0.25f));
    params.push_back (std::make_unique<juce::AudioParameterInt> ("bend_range", "Bend Range", 1, 12, 2));

    params.push_back (std::make_unique<juce::AudioParameterFloat> ("drive", "Drive", 0.0f, 1.0f, 0.1f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("delay_mix", "Delay Mix", 0.0f, 1.0f, 0.14f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("delay_time", "Delay Time", 0.08f, 0.85f, 0.45f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("delay_fb", "Delay Feedback", 0.0f, 0.82f, 0.22f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("reverb_mix", "Reverb Mix", 0.0f, 1.0f, 0.24f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("master", "Master Gain", 0.0f, 1.0f, 0.82f));

    return { params.begin(), params.end() };
}

void MaqamAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    const size_t maxDelaySamples = static_cast<size_t> (sampleRate * 1.5);
    delayLineL.assign (maxDelaySamples, 0.0f);
    delayLineR.assign (maxDelaySamples, 0.0f);
    delayWritePos = 0;

    juce::dsp::ProcessSpec spec { sampleRate, static_cast<juce::uint32> (samplesPerBlock), 1 };
    toneFilterL.prepare (spec);
    toneFilterR.prepare (spec);
    toneFilterL.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    toneFilterR.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    reverb.prepare ({ sampleRate, static_cast<juce::uint32> (samplesPerBlock), 2 });

    for (auto& voice : voices)
    {
        voice.env.setSampleRate (sampleRate);
        voice.ksBuffer.assign (static_cast<size_t> (sampleRate / 40.0) + 4, 0.0f);
    }
}

void MaqamAudioProcessor::releaseResources() {}

bool MaqamAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

float MaqamAudioProcessor::midiToMicroFreq (int midiNote) const
{
    const float totalSemis = static_cast<float> (midiNote - 69) + pitchBendSemitones;
    return 440.0f * std::pow (2.0f, totalSemis / 12.0f);
}

void MaqamAudioProcessor::startVoice (int midiNote, float velocity)
{
    Voice* target = nullptr;
    for (auto& v : voices)
    {
        if (v.active && v.midiNote == midiNote) { target = &v; break; }
    }
    if (!target)
    {
        for (auto& v : voices)
        {
            if (!v.active && !v.env.isActive()) { target = &v; break; }
        }
    }
    if (!target) target = &voices[0];

    const float attack = apvts.getRawParameterValue ("attack")->load();
    const float decay = apvts.getRawParameterValue ("decay")->load();
    const float sustain = apvts.getRawParameterValue ("sustain")->load();
    const float release = apvts.getRawParameterValue ("release")->load();
    const float pick = apvts.getRawParameterValue ("pick")->load();
    const float freq = midiToMicroFreq (midiNote);

    target->active = true;
    target->midiNote = midiNote;
    target->velocity = velocity;
    target->targetFreq = freq;
    target->currentFreq = freq;
    target->ageSeconds = 0.0f;
    target->vibratoPhase = 0.0f;
    target->env.setParameters ({ attack, decay, sustain, release });
    target->env.noteOn();

    // Seed Karplus-Strong delay buffer for plucked engines (Oud, Qanun, Saz, Santur)
    const size_t delayLen = std::clamp<size_t> (static_cast<size_t> (currentSampleRate / std::max (45.0f, freq)), 8, target->ksBuffer.size() - 2);
    for (size_t i = 0; i < delayLen; ++i)
    {
        const float white = rng.nextFloat() * 2.0f - 1.0f;
        target->ksBuffer[i] = white * (0.65f + pick * 0.55f);
    }
    std::fill (target->ksBuffer.begin() + static_cast<long> (delayLen), target->ksBuffer.end(), 0.0f);
    target->ksPos = 0;
    target->ksPrev = 0.0f;
}

void MaqamAudioProcessor::stopVoice (int midiNote)
{
    for (auto& v : voices)
    {
        if (v.active && v.midiNote == midiNote)
        {
            v.env.noteOff();
            v.active = false;
        }
    }
}

float MaqamAudioProcessor::renderVoiceSample (Voice& v, int engineId, float brightness, float body,
                                              float detune, float pickOrBreath, float vibRate,
                                              float vibDepth, float vibDelay, float glideSec)
{
    const float dt = 1.0f / static_cast<float> (currentSampleRate);
    v.ageSeconds += dt;
    v.targetFreq = midiToMicroFreq (v.midiNote);
    const float glideCoeff = glideSec > 0.002f ? std::min (1.0f, dt / (glideSec * 0.35f)) : 1.0f;
    v.currentFreq += (v.targetFreq - v.currentFreq) * glideCoeff;

    v.vibratoPhase += vibRate * dt;
    if (v.vibratoPhase >= 1.0f) v.vibratoPhase -= 1.0f;
    const float vibEnv = vibDelay > 0.01f ? std::min (1.0f, v.ageSeconds / vibDelay) : 1.0f;
    const float vibCents = std::sin (v.vibratoPhase * kTwoPi) * vibEnv * (vibDepth * 38.0f + modWheel * 42.0f);
    const float freq = v.currentFreq * std::pow (2.0f, vibCents / 1200.0f);

    float out = 0.0f;
    if (engineId <= 3)
    {
        // Karplus-Strong physical modeling (Oud, Qanun, Saz, Santur)
        const size_t delayLen = std::clamp<size_t> (static_cast<size_t> (currentSampleRate / std::max (45.0f, freq)), 8, v.ksBuffer.size() - 2);
        const size_t idx = v.ksPos % delayLen;
        const float sample = v.ksBuffer[idx];
        const float damp = engineId == 0 ? (0.42f - brightness * 0.22f) : (0.24f - brightness * 0.16f);
        const float fb = engineId == 3 ? 0.9968f : (engineId == 1 ? 0.9958f : (engineId == 2 ? 0.9935f : 0.9918f));
        const float filtered = ((1.0f - damp) * sample + damp * v.ksPrev) * fb;
        v.ksPrev = sample;
        v.ksBuffer[idx] = filtered;
        v.ksPos = (idx + 1) % delayLen;
        out = sample * (0.95f + body * 0.25f);
    }
    else if (engineId == 4)
    {
        // Ney (warm flute harmonics + breath noise)
        v.phase += freq * dt;
        if (v.phase >= 1.0f) v.phase -= 1.0f;
        const float breath = (rng.nextFloat() * 2.0f - 1.0f) * (0.04f + pickOrBreath * 0.14f);
        out = std::sin (v.phase * kTwoPi) * 0.72f + std::sin (v.phase * 2.0f * kTwoPi) * (0.12f + brightness * 0.18f) + breath;
    }
    else if (engineId == 5 || engineId == 7)
    {
        // Kamancheh / Tarab Lead (dual detuned saw)
        const float spread = std::pow (2.0f, (4.0f + detune * 18.0f) / 1200.0f);
        v.phase += (freq / spread) * dt;
        v.phase2 += (freq * spread) * dt;
        if (v.phase >= 1.0f) v.phase -= 1.0f;
        if (v.phase2 >= 1.0f) v.phase2 -= 1.0f;
        const float saw1 = 2.0f * v.phase - 1.0f;
        const float saw2 = 2.0f * v.phase2 - 1.0f;
        out = (saw1 + saw2) * 0.36f;
    }
    else
    {
        // Mizmar double-reed (saw + square)
        v.phase += freq * dt;
        if (v.phase >= 1.0f) v.phase -= 1.0f;
        const float saw = 2.0f * v.phase - 1.0f;
        const float sq = v.phase < 0.45f ? 1.0f : -1.0f;
        out = saw * 0.42f + sq * 0.24f;
    }

    return out * v.env.getNextSample() * v.velocity;
}

void MaqamAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    keyboardState.processNextMidiBuffer (midiMessages, 0, buffer.getNumSamples(), true);

    const float bendRange = static_cast<float> (apvts.getRawParameterValue ("bend_range")->load());
    for (const auto metadata : midiMessages)
    {
        const auto msg = metadata.getMessage();
        if (msg.isNoteOn())
            startVoice (msg.getNoteNumber(), msg.getFloatVelocity());
        else if (msg.isNoteOff())
            stopVoice (msg.getNoteNumber());
        else if (msg.isPitchWheel())
            pitchBendSemitones = ((msg.getPitchWheelValue() - 8192) / 8192.0f) * bendRange;
        else if (msg.isController() && msg.getControllerNumber() == 1)
            modWheel = msg.getControllerValue() / 127.0f;
    }

    const int engineId = static_cast<int> (apvts.getRawParameterValue ("engine")->load());
    const float brightness = apvts.getRawParameterValue ("brightness")->load();
    const float body = apvts.getRawParameterValue ("body")->load();
    const float detune = apvts.getRawParameterValue ("detune")->load();
    const float pick = apvts.getRawParameterValue ("pick")->load();
    const float glide = apvts.getRawParameterValue ("glide")->load();
    const float vibRate = apvts.getRawParameterValue ("vib_rate")->load();
    const float vibDepth = apvts.getRawParameterValue ("vib_depth")->load();
    const float vibDelay = apvts.getRawParameterValue ("vib_delay")->load();
    const float drive = apvts.getRawParameterValue ("drive")->load();
    const float delayMix = apvts.getRawParameterValue ("delay_mix")->load();
    const float delayTimeSec = apvts.getRawParameterValue ("delay_time")->load();
    const float delayFb = apvts.getRawParameterValue ("delay_fb")->load();
    const float reverbMix = apvts.getRawParameterValue ("reverb_mix")->load();
    const float master = apvts.getRawParameterValue ("master")->load();

    const float cutoff = 700.0f + brightness * 9500.0f;
    toneFilterL.setCutoffFrequency (cutoff);
    toneFilterR.setCutoffFrequency (cutoff);
    toneFilterL.setResonance (0.7f + body * 0.9f);
    toneFilterR.setResonance (0.7f + body * 0.9f);

    const float driveGain = 1.0f + drive * 6.0f;
    const float driveNorm = 1.0f / std::tanh (driveGain);
    const size_t delaySamples = std::clamp<size_t> (static_cast<size_t> (delayTimeSec * currentSampleRate), 16, delayLineL.size() - 1);
    const size_t delaySamplesR = std::max<size_t> (16, static_cast<size_t> (delaySamples * 0.75f));

    auto* outL = buffer.getWritePointer (0);
    auto* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : outL;

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        float dry = 0.0f;
        for (auto& v : voices)
        {
            if (v.env.isActive())
                dry += renderVoiceSample (v, engineId, brightness, body, detune, pick, vibRate, vibDepth, vibDelay, glide);
        }

        dry *= 0.42f;
        float sL = toneFilterL.processSample (0, dry);
        float sR = toneFilterR.processSample (0, dry);

        // Warm soft saturation
        sL = std::tanh (sL * driveGain) * driveNorm;
        sR = std::tanh (sR * driveGain) * driveNorm;

        // Stereo ping-pong delay
        const size_t readL = (delayWritePos + delayLineL.size() - delaySamples) % delayLineL.size();
        const size_t readR = (delayWritePos + delayLineR.size() - delaySamplesR) % delayLineR.size();
        const float tapL = delayLineL[readL];
        const float tapR = delayLineR[readR];
        delayLineL[delayWritePos] = sL + tapR * delayFb;
        delayLineR[delayWritePos] = sR + tapL * delayFb;
        delayWritePos = (delayWritePos + 1) % delayLineL.size();

        outL[i] = (sL + tapL * delayMix * 0.65f) * master;
        outR[i] = (sR + tapR * delayMix * 0.65f) * master;
    }

    juce::dsp::Reverb::Parameters revParams;
    revParams.roomSize = 0.68f;
    revParams.damping = 0.48f;
    revParams.wetLevel = reverbMix * 0.55f;
    revParams.dryLevel = 1.0f - reverbMix * 0.25f;
    revParams.width = 0.9f;
    reverb.setParameters (revParams);

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> context (block);
    reverb.process (context);
}

juce::AudioProcessorEditor* MaqamAudioProcessor::createEditor()
{
    return new MaqamAudioProcessorEditor (*this);
}

void MaqamAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void MaqamAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MaqamAudioProcessor();
}
