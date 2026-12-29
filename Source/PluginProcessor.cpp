#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    constexpr float minTimeMs = 1.0f;
    constexpr float maxTimeMs = 5000.0f;
    constexpr double detectorAttackMs = 0.5;
    constexpr double detectorReleaseMs = 10.0;
    constexpr float hysteresisRatio = 0.5f; // Reset threshold is 6.02 dB below trigger.

    float getParam(juce::AudioProcessorValueTreeState& state, const char* id)
    {
        return state.getRawParameterValue(id)->load();
    }

    double millisecondsToSamples(double milliseconds, double sampleRate)
    {
        return juce::jmax(1.0, milliseconds * 0.001 * sampleRate);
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

    // Kept as a host-visible parameter, but not shown as a fifth GUI control.
    p.push_back(std::make_unique<AudioParameterFloat>(
        ParameterID{"threshold", 1}, "Trigger",
        NormalisableRange<float>(-60.0f, 0.0f, 0.1f), -30.0f, " dB"));

    return { p.begin(), p.end() };
}

void ADSRAudioProcessor::prepareToPlay(double sampleRate, int)
{
    sampleRateHz = sampleRate > 0.0 ? sampleRate : 44100.0;
    currentLevel = 0.0;
    stageStartLevel = 0.0;
    stageElapsedSamples = 0;
    detectorEnvelope = 0.0f;
    detectorArmed = true;
    gateActive = false;
    stage = Stage::idle;
}

bool ADSRAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();

    if (in != out)
        return false;

    return in == juce::AudioChannelSet::mono()
        || in == juce::AudioChannelSet::stereo();
}

void ADSRAudioProcessor::startAttack()
{
    // Retrigger from the current level rather than abruptly jumping to zero.
    // This restarts the attack slope without introducing a hard discontinuity.
    stage = Stage::attack;
    stageStartLevel = currentLevel;
    stageElapsedSamples = 0;
}

void ADSRAudioProcessor::startRelease()
{
    stage = Stage::release;
    stageStartLevel = currentLevel;
    stageElapsedSamples = 0;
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

    const float triggerThreshold = juce::Decibels::decibelsToGain(thresholdDb);
    const float resetThreshold = triggerThreshold * hysteresisRatio;

    const double attackSamples = millisecondsToSamples(attackMs, sampleRateHz);
    const double decaySamples = millisecondsToSamples(decayMs, sampleRateHz);
    const double releaseSamples = millisecondsToSamples(releaseMs, sampleRateHz);

    // One-pole detector smoothing. Fast attack catches transients; a short
    // release smooths waveform zero-crossings without holding the detector
    // high for too long between drum hits.
    const float detectorAttackCoefficient = static_cast<float>(
        std::exp(-1.0 / millisecondsToSamples(detectorAttackMs, sampleRateHz)));
    const float detectorReleaseCoefficient = static_cast<float>(
        std::exp(-1.0 / millisecondsToSamples(detectorReleaseMs, sampleRateHz)));

    for (int i = 0; i < samples; ++i)
    {
        float inputPeak = 0.0f;
        for (int ch = 0; ch < channels; ++ch)
            inputPeak = juce::jmax(inputPeak, std::abs(buffer.getReadPointer(ch)[i]));

        const float detectorCoefficient = inputPeak > detectorEnvelope
            ? detectorAttackCoefficient : detectorReleaseCoefficient;

        detectorEnvelope = detectorCoefficient * detectorEnvelope
            + (1.0f - detectorCoefficient) * inputPeak;

        // Hysteresis: after a trigger, the detector must fall below the lower
        // reset threshold before it can arm for another transient.
        if (!detectorArmed && detectorEnvelope <= resetThreshold)
            detectorArmed = true;

        // A single upward threshold crossing creates one trigger event.
        // It can retrigger during Attack, Decay, Sustain or Release.
        if (detectorArmed && detectorEnvelope >= triggerThreshold)
        {
            detectorArmed = false;
            gateActive = true;
            startAttack();
        }

        // The input has fallen sufficiently below threshold: release the
        // current envelope. A later transient can retrigger it during release.
        if (gateActive && detectorEnvelope <= resetThreshold)
        {
            gateActive = false;
            if (stage != Stage::idle && stage != Stage::release)
                startRelease();
        }

        switch (stage)
        {
            case Stage::idle:
                currentLevel = 0.0;
                break;

            case Stage::attack:
            {
                ++stageElapsedSamples;
                const double progress = juce::jmin(1.0, stageElapsedSamples / attackSamples);
                currentLevel = stageStartLevel + (1.0 - stageStartLevel) * progress;

                if (progress >= 1.0)
                {
                    currentLevel = 1.0;
                    stage = Stage::decay;
                    stageStartLevel = 1.0;
                    stageElapsedSamples = 0;
                }
                break;
            }

            case Stage::decay:
            {
                ++stageElapsedSamples;
                const double progress = juce::jmin(1.0, stageElapsedSamples / decaySamples);
                currentLevel = 1.0 + (static_cast<double>(sustain) - 1.0) * progress;

                if (progress >= 1.0)
                {
                    currentLevel = sustain;
                    stage = gateActive ? Stage::sustain : Stage::release;
                    stageStartLevel = currentLevel;
                    stageElapsedSamples = 0;
                }
                break;
            }

            case Stage::sustain:
                currentLevel = sustain;
                break;

            case Stage::release:
            {
                ++stageElapsedSamples;
                const double progress = juce::jmin(1.0, stageElapsedSamples / releaseSamples);
                currentLevel = stageStartLevel * (1.0 - progress);

                if (progress >= 1.0 || currentLevel <= 0.000001)
                {
                    currentLevel = 0.0;
                    stage = Stage::idle;
                    stageElapsedSamples = 0;
                }
                break;
            }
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
