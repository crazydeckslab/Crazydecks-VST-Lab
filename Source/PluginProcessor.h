#pragma once
#include <JuceHeader.h>

class ADSRAudioProcessor final : public juce::AudioProcessor
{
public:
    ADSRAudioProcessor();
    ~ADSRAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "ADSR"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    enum class Stage { idle, attack, decay, sustain, release };

    void startAttack();
    void startRelease();

    Stage stage = Stage::idle;
    double currentLevel = 0.0;
    double stageStartLevel = 0.0;
    double sampleRateHz = 44100.0;
    int64_t stageElapsedSamples = 0;

    // Rectified, smoothed input level used by the audio-trigger detector.
    float detectorEnvelope = 0.0f;
    bool detectorArmed = true;
    bool gateActive = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ADSRAudioProcessor)
};
