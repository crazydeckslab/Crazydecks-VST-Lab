#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    constexpr float minTimeMs = 1.0f;
    constexpr float maxTimeMs = 5000.0f;

    float getParam(juce::AudioProcessorValueTreeState& state, const char* id)
    {
        return state.getRawParameterValue(id)->load();
    }
}

ADSRAudioProcessor::ADSRAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout ADSRAudioProcessor::createParameterLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    p.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"attack", 1}, "Attack",
        NormalisableRange<float>(minTimeMs, maxTimeMs, 1.0f, 0.35f), 10.0f, " ms"));
    p.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"decay", 1}, "Decay",
        NormalisableRange<float>(minTimeMs, maxTimeMs, 1.0f, 0.35f), 180.0f, " ms"));
    p.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"sustain", 1}, "Sustain",
        NormalisableRange<float>(0.0f, 100.0f, 0.1f), 65.0f, " %"));
    p.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"release", 1}, "Release",
        NormalisableRange<float>(minTimeMs, maxTimeMs, 1.0f, 0.35f), 250.0f, " ms"));
    p.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"threshold", 1}, "Trigger",
        NormalisableRange<float>(-60.0f, 0.0f, 0.1f), -30.0f, " dB"));
    return { p.begin(), p.end() };
}

void ADSRAudioProcessor::prepareToPlay(double sampleRate, int)
{
    sampleRateHz = sampleRate > 0.0 ? sampleRate : 44100.0;
    currentLevel = 0.0;
    previousDetector = 0.0f;
    stage = Stage::idle;
}

bool ADSRAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    if (in != out) return false;
    return in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo();
}

void ADSRAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = buffer.getNumChannels();
    const int samples = buffer.getNumSamples();

    const float attackMs = getParam(parameters, "attack");
    const float decayMs = getParam(parameters, "decay");
    const float sustain = getParam(parameters, "sustain") * 0.01f;
    const float releaseMs = getParam(parameters, "release");
    const float thresholdDb = getParam(parameters, "threshold");
    const float threshold = juce::Decibels::decibelsToGain(thresholdDb);

    const double attackStep = 1.0 / juce::jmax(1.0, (attackMs * 0.001) * sampleRateHz);
    const double decayStep = (1.0 - sustain) / juce::jmax(1.0, (decayMs * 0.001) * sampleRateHz);
    const double releaseStep = juce::jmax(0.000001, currentLevel) /
        juce::jmax(1.0, (releaseMs * 0.001) * sampleRateHz);

    for (int i = 0; i < samples; ++i)
    {
        float detector = 0.0f;
        for (int ch = 0; ch < channels; ++ch)
            detector = juce::jmax(detector, std::abs(buffer.getReadPointer(ch)[i]));

        // Light smoothing prevents single-sample zero crossings from retriggering the gate.
        const float smooth = detector > previousDetector
            ? 0.65f * detector + 0.35f * previousDetector
            : 0.18f * detector + 0.82f * previousDetector;
        previousDetector = smooth;
        const bool triggered = smooth >= threshold;

        if (triggered && (stage == Stage::idle || stage == Stage::release))
            stage = Stage::attack;
        else if (!triggered && stage != Stage::idle && stage != Stage::release)
            stage = Stage::release;

        switch (stage)
        {
            case Stage::idle:
                currentLevel = 0.0;
                break;
            case Stage::attack:
                currentLevel += attackStep;
                if (currentLevel >= 1.0)
                {
                    currentLevel = 1.0;
                    stage = Stage::decay;
                }
                break;
            case Stage::decay:
                currentLevel -= decayStep;
                if (currentLevel <= sustain)
                {
                    currentLevel = sustain;
                    stage = triggered ? Stage::sustain : Stage::release;
                }
                break;
            case Stage::sustain:
                currentLevel = sustain;
                break;
            case Stage::release:
                currentLevel -= releaseStep;
                if (currentLevel <= 0.00001)
                {
                    currentLevel = 0.0;
                    stage = Stage::idle;
                }
                break;
        }

        const float gain = static_cast<float>(juce::jlimit(0.0, 1.0, currentLevel));
        for (int ch = 0; ch < channels; ++ch)
            buffer.getWritePointer(ch)[i] *= gain;
    }
}

juce::AudioProcessorEditor* ADSRAudioProcessor::createEditor()
{
    return new ADSRAudioProcessorEditor(*this);
}

void ADSRAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void ADSRAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ADSRAudioProcessor();
}
