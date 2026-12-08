#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class EnvelopeGraph final : public juce::Component
{
public:
    explicit EnvelopeGraph(ADSRAudioProcessor& p);
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;

private:
    ADSRAudioProcessor& processor;
    enum Handle { none, attackHandle, decayHandle, releaseHandle };
    Handle selected = none;
    juce::Rectangle<float> plotArea() const;
    juce::Point<float> attackPoint() const;
    juce::Point<float> decayPoint() const;
    juce::Point<float> releasePoint() const;
    void setParam(const char* id, float value);
};

class ADSRAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit ADSRAudioProcessorEditor(ADSRAudioProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    ADSRAudioProcessor& processor;
    EnvelopeGraph graph;
    juce::Slider attack, decay, sustain, release, threshold;
    juce::Label title, subtitle;
    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<Attachment> attackAttachment, decayAttachment, sustainAttachment,
        releaseAttachment, thresholdAttachment;

    void setupSlider(juce::Slider&, const juce::String&, bool percent = false);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ADSRAudioProcessorEditor)
};
