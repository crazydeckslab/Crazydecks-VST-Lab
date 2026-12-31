#pragma once
#include <JuceHeader.h>
#include <atomic>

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
    float getInputLevel() const noexcept { return inputLevel.load(std::memory_order_relaxed); }
    float getTriggerActivity() const noexcept { return triggerActivity.load(std::memory_order_relaxed); }

private:
    enum class Stage { idle, attack, decay, sustain, release };
    void startAttack();
    void startRelease();
    Stage stage = Stage::idle;
    double currentLevel = 0.0, stageStartLevel = 0.0, sampleRateHz = 44100.0;
    int64_t stageElapsedSamples = 0;
    float detectorEnvelope = 0.0f;
    bool detectorArmed = true, gateActive = false;
    std::atomic<float> inputLevel { 0.0f }, triggerActivity { 0.0f };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ADSRAudioProcessor)
};
