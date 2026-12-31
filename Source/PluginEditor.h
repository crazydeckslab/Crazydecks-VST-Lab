#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class EnvelopeGraph final : public juce::Component {
public:
 explicit EnvelopeGraph(ADSRAudioProcessor&);
 void paint(juce::Graphics&) override;
 void mouseDown(const juce::MouseEvent&) override;
 void mouseDrag(const juce::MouseEvent&) override;
private:
 ADSRAudioProcessor& processor;
 enum Handle { none, attackHandle, decayHandle, releaseHandle };
 Handle selected=none;
 juce::Rectangle<float> plotArea() const;
 juce::Point<float> attackPoint() const;
 juce::Point<float> decayPoint() const;
 juce::Point<float> releasePoint() const;
 void setParam(const char*,float);
};

class ADSRAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
 explicit ADSRAudioProcessorEditor(ADSRAudioProcessor&);
 void paint(juce::Graphics&) override;
 void resized() override;
private:
 void timerCallback() override;
 void setupSlider(juce::Slider&,juce::Label&,const juce::String&);
 ADSRAudioProcessor& processor;
 EnvelopeGraph graph;
 juce::Slider attack,decay,sustain,release,threshold;
 juce::Label title,subtitle,version,attackLabel,decayLabel,sustainLabel,releaseLabel,thresholdLabel,inputLabel,triggerLabel;
 juce::Rectangle<int> meterBounds;
 using Attachment=juce::AudioProcessorValueTreeState::SliderAttachment;
 std::unique_ptr<Attachment> attackAttachment,decayAttachment,sustainAttachment,releaseAttachment,thresholdAttachment;
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ADSRAudioProcessorEditor)
};
