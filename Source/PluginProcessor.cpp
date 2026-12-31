#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace {
constexpr float minTimeMs = 1.0f, maxTimeMs = 5000.0f;
constexpr double detectorAttackMs = 0.5, detectorReleaseMs = 10.0;
constexpr float hysteresisRatio = 0.5f;
float getParam(juce::AudioProcessorValueTreeState& s, const char* id) { return s.getRawParameterValue(id)->load(); }
double msToSamples(double ms, double sr) { return juce::jmax(1.0, ms * 0.001 * sr); }
}

ADSRAudioProcessor::ADSRAudioProcessor()
 : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
   .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
   parameters(*this, nullptr, "PARAMETERS", createParameterLayout()) {}

juce::AudioProcessorValueTreeState::ParameterLayout ADSRAudioProcessor::createParameterLayout() {
 using namespace juce;
 std::vector<std::unique_ptr<RangedAudioParameter>> p;
 p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"attack",1},"Attack",NormalisableRange<float>(minTimeMs,maxTimeMs,1.0f,0.35f),10.0f," ms"));
 p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"decay",1},"Decay",NormalisableRange<float>(minTimeMs,maxTimeMs,1.0f,0.35f),180.0f," ms"));
 p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"sustain",1},"Sustain",NormalisableRange<float>(0.0f,100.0f,0.1f),65.0f," %"));
 p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"release",1},"Release",NormalisableRange<float>(minTimeMs,maxTimeMs,1.0f,0.35f),250.0f," ms"));
 p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"threshold",1},"Trigger Threshold",NormalisableRange<float>(-60.0f,0.0f,0.1f),-30.0f," dB"));
 return {p.begin(),p.end()};
}
void ADSRAudioProcessor::prepareToPlay(double sr,int) {
 sampleRateHz=sr>0.0?sr:44100.0; currentLevel=stageStartLevel=0.0; stageElapsedSamples=0;
 detectorEnvelope=0.0f; detectorArmed=true; gateActive=false; stage=Stage::idle;
 inputLevel.store(0.0f); triggerActivity.store(0.0f);
}
bool ADSRAudioProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
 const auto in=l.getMainInputChannelSet(), out=l.getMainOutputChannelSet();
 return in==out && (in==juce::AudioChannelSet::mono() || in==juce::AudioChannelSet::stereo());
}
void ADSRAudioProcessor::startAttack() { stage=Stage::attack; stageStartLevel=currentLevel; stageElapsedSamples=0; }
void ADSRAudioProcessor::startRelease() { stage=Stage::release; stageStartLevel=currentLevel; stageElapsedSamples=0; }

void ADSRAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,juce::MidiBuffer&) {
 juce::ScopedNoDenormals noDenormals;
 const int channels=buffer.getNumChannels(), samples=buffer.getNumSamples();
 const float attackMs=getParam(parameters,"attack"), decayMs=getParam(parameters,"decay");
 const float sustain=getParam(parameters,"sustain")*0.01f, releaseMs=getParam(parameters,"release");
 const float threshold=juce::Decibels::decibelsToGain(getParam(parameters,"threshold"));
 const float resetThreshold=threshold*hysteresisRatio;
 const double attackSamples=msToSamples(attackMs,sampleRateHz), decaySamples=msToSamples(decayMs,sampleRateHz);
 const double releaseSamples=msToSamples(releaseMs,sampleRateHz);
 const float atkCoeff=static_cast<float>(std::exp(-1.0/msToSamples(detectorAttackMs,sampleRateHz)));
 const float relCoeff=static_cast<float>(std::exp(-1.0/msToSamples(detectorReleaseMs,sampleRateHz)));
 float blockPeak=0.0f, activity=triggerActivity.load(std::memory_order_relaxed);
 const float activityFall=static_cast<float>(1.0/(0.12*sampleRateHz));
 for(int i=0;i<samples;++i) {
  float peak=0.0f;
  for(int ch=0;ch<channels;++ch) peak=juce::jmax(peak,std::abs(buffer.getReadPointer(ch)[i]));
  blockPeak=juce::jmax(blockPeak,peak);
  const float coeff=peak>detectorEnvelope?atkCoeff:relCoeff;
  detectorEnvelope=coeff*detectorEnvelope+(1.0f-coeff)*peak;
  if(!detectorArmed && detectorEnvelope<=resetThreshold) detectorArmed=true;
  if(detectorArmed && detectorEnvelope>=threshold) {
   detectorArmed=false; gateActive=true; startAttack(); activity=1.0f;
  }
  if(gateActive && detectorEnvelope<=resetThreshold) {
   gateActive=false; if(stage!=Stage::idle && stage!=Stage::release) startRelease();
  }
  switch(stage) {
   case Stage::idle: currentLevel=0.0; break;
   case Stage::attack: {
    ++stageElapsedSamples; const double t=juce::jmin(1.0,stageElapsedSamples/attackSamples);
    currentLevel=stageStartLevel+(1.0-stageStartLevel)*t;
    if(t>=1.0) { currentLevel=1.0; stage=Stage::decay; stageStartLevel=1.0; stageElapsedSamples=0; }
    break;
   }
   case Stage::decay: {
    ++stageElapsedSamples; const double t=juce::jmin(1.0,stageElapsedSamples/decaySamples);
    currentLevel=1.0+(static_cast<double>(sustain)-1.0)*t;
    if(t>=1.0) { currentLevel=sustain; stage=gateActive?Stage::sustain:Stage::release; stageStartLevel=currentLevel; stageElapsedSamples=0; }
    break;
   }
   case Stage::sustain: currentLevel=sustain; break;
   case Stage::release: {
    ++stageElapsedSamples; const double t=juce::jmin(1.0,stageElapsedSamples/releaseSamples);
    currentLevel=stageStartLevel*(1.0-t);
    if(t>=1.0 || currentLevel<=0.000001) { currentLevel=0.0; stage=Stage::idle; stageElapsedSamples=0; }
    break;
   }
  }
  const float gain=static_cast<float>(juce::jlimit(0.0,1.0,currentLevel));
  for(int ch=0;ch<channels;++ch) buffer.getWritePointer(ch)[i]*=gain;
  activity=juce::jmax(0.0f,activity-activityFall);
 }
 inputLevel.store(blockPeak,std::memory_order_relaxed);
 triggerActivity.store(activity,std::memory_order_relaxed);
}
juce::AudioProcessorEditor* ADSRAudioProcessor::createEditor(){ return new ADSRAudioProcessorEditor(*this); }
void ADSRAudioProcessor::getStateInformation(juce::MemoryBlock& dest) {
 auto state=parameters.copyState(); std::unique_ptr<juce::XmlElement> xml(state.createXml()); copyXmlToBinary(*xml,dest);
}
void ADSRAudioProcessor::setStateInformation(const void* data,int size) {
 std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data,size));
 if(xml!=nullptr && xml->hasTagName(parameters.state.getType())) parameters.replaceState(juce::ValueTree::fromXml(*xml));
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){ return new ADSRAudioProcessor(); }
