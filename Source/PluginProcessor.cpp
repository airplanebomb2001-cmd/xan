#include "PluginProcessor.h"
#include "PluginEditor.h"

BatzlabAudioProcessor::BatzlabAudioProcessor()
 : AudioProcessor(BusesProperties()
      .withInput("Input", juce::AudioChannelSet::stereo(), true)
      .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
   parameters(*this, nullptr, "BATZLAB", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout BatzlabAudioProcessor::createParameterLayout()
{
    using P = juce::AudioProcessorValueTreeState;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto add = [&p](const char* id, const char* name, float lo, float hi, float def)
    {
        p.push_back(std::make_unique<juce::AudioParameterFloat>(id, name,
            juce::NormalisableRange<float>(lo, hi, 0.01f), def));
    };
    add("drive", "Drive", 0.0f, 24.0f, 4.0f);
    add("crush", "Crush", 0.0f, 1.0f, 0.0f);
    add("cutoff", "Filter", 200.0f, 20000.0f, 18000.0f);
    add("delay", "Delay", 0.0f, 0.8f, 0.0f);
    add("feedback", "Feedback", 0.0f, 0.9f, 0.25f);
    add("reverb", "Reverb", 0.0f, 1.0f, 0.0f);
    add("width", "Width", 0.0f, 2.0f, 1.0f);
    add("mix", "Wet", 0.0f, 1.0f, 1.0f);
    add("output", "Output", -18.0f, 6.0f, 0.0f);
    return { p.begin(), p.end() };
}

void BatzlabAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = (juce::uint32) samplesPerBlock;
    spec.numChannels = (juce::uint32) getTotalNumOutputChannels();
    filter.prepare(spec);
    filter.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    reverb.prepare(spec);
    delayBuffer.setSize(getTotalNumOutputChannels(), (int) sampleRate * 2);
    delayBuffer.clear();
    delayWritePosition = 0;
}

void BatzlabAudioProcessor::releaseResources() {}

void BatzlabAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = buffer.getNumChannels();
    const int samples = buffer.getNumSamples();
    juce::AudioBuffer<float> dry(buffer.getNumChannels(), samples);
    dry.makeCopyOf(buffer);

    const float drive = parameters.getRawParameterValue("drive")->load();
    const float crush = parameters.getRawParameterValue("crush")->load();
    const float cutoff = parameters.getRawParameterValue("cutoff")->load();
    const float delayAmount = parameters.getRawParameterValue("delay")->load();
    const float feedback = parameters.getRawParameterValue("feedback")->load();
    const float wetReverb = parameters.getRawParameterValue("reverb")->load();
    const float width = parameters.getRawParameterValue("width")->load();
    const float mix = parameters.getRawParameterValue("mix")->load();
    const float output = juce::Decibels::decibelsToGain(parameters.getRawParameterValue("output")->load());

    filter.setCutoffFrequency(cutoff);
    const float gain = juce::Decibels::decibelsToGain(drive);
    const int delaySamples = juce::jlimit(1, delayBuffer.getNumSamples() - 1,
        (int)(delayAmount * (float) spec.sampleRate));

    for (int ch = 0; ch < channels; ++ch)
    {
        auto* data = buffer.getWritePointer(ch);
        auto* delay = delayBuffer.getWritePointer(ch);
        for (int i = 0; i < samples; ++i)
        {
            float x = data[i] * gain;
            x = std::tanh(x);
            if (crush > 0.001f)
            {
                const float levels = 256.0f - crush * 250.0f;
                x = std::round(x * levels) / levels;
            }
            x = filter.processSample(ch, x);
            const int readPos = (delayWritePosition - delaySamples + delayBuffer.getNumSamples()) % delayBuffer.getNumSamples();
            const float echo = delay[readPos];
            delay[delayWritePosition] = x + echo * feedback;
            data[i] = x + echo * (delayAmount > 0.001f ? 0.55f : 0.0f);
            delayWritePosition = (delayWritePosition + 1) % delayBuffer.getNumSamples();
        }
    }

    juce::dsp::Reverb::Parameters rp;
    rp.roomSize = 0.55f;
    rp.damping = 0.45f;
    rp.wetLevel = wetReverb;
    rp.dryLevel = 1.0f - wetReverb * 0.5f;
    rp.width = 1.0f;
    reverb.setParameters(rp);
    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> context(block);
    reverb.process(context);

    if (channels >= 2)
    {
        auto* l = buffer.getWritePointer(0);
        auto* r = buffer.getWritePointer(1);
        for (int i = 0; i < samples; ++i)
        {
            const float mid = (l[i] + r[i]) * 0.5f;
            const float side = (l[i] - r[i]) * 0.5f * width;
            l[i] = mid + side;
            r[i] = mid - side;
        }
    }

    for (int ch = 0; ch < channels; ++ch)
    {
        auto* wet = buffer.getWritePointer(ch);
        auto* original = dry.getReadPointer(ch);
        for (int i = 0; i < samples; ++i)
            wet[i] = ((1.0f - mix) * original[i] + mix * wet[i]) * output;
    }
}

juce::AudioProcessorEditor* BatzlabAudioProcessor::createEditor()
{
    return new BatzlabAudioProcessorEditor(*this);
}

void BatzlabAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, dest);
}

void BatzlabAudioProcessor::setStateInformation(const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (xml != nullptr && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}
