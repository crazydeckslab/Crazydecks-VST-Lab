#include "PluginEditor.h"

namespace {
const juce::Colour bg(0xff17191d), panel(0xff22262c), panel2(0xff292e35), accent(0xffff8a35), ink(0xfff1eee9), muted(0xff9ca3ad), grid(0xff343a43);
}
EnvelopeGraph::EnvelopeGraph(ADSRAudioProcessor& p):processor(p){}
juce::Rectangle<float> EnvelopeGraph::plotArea() const { return getLocalBounds().toFloat().reduced(28.0f,34.0f); }
juce::Point<float> EnvelopeGraph::attackPoint() const {
 auto r=plotArea(); float a=processor.parameters.getRawParameterValue("attack")->load();
 return {r.getX()+juce::jmap(a,1.0f,5000.0f,0.04f,0.35f)*r.getWidth(),r.getY()};
}
juce::Point<float> EnvelopeGraph::decayPoint() const {
 auto r=plotArea(); float a=processor.parameters.getRawParameterValue("attack")->load(),d=processor.parameters.getRawParameterValue("decay")->load();
 float x=juce::jmap(a+d,2.0f,10000.0f,0.08f,0.72f),s=processor.parameters.getRawParameterValue("sustain")->load()*0.01f;
 return {r.getX()+x*r.getWidth(),r.getBottom()-s*r.getHeight()};
}
juce::Point<float> EnvelopeGraph::releasePoint() const {
 auto r=plotArea(); float rel=processor.parameters.getRawParameterValue("release")->load();
 return {r.getX()+juce::jmap(rel,1.0f,5000.0f,0.78f,0.98f)*r.getWidth(),r.getBottom()};
}
void EnvelopeGraph::setParam(const char* id,float value) {
 if(auto* p=processor.parameters.getParameter(id)){auto range=processor.parameters.getParameterRange(id);p->beginChangeGesture();p->setValueNotifyingHost(range.convertTo0to1(value));p->endChangeGesture();}
}
void EnvelopeGraph::paint(juce::Graphics& g) {
 auto bounds=getLocalBounds().toFloat(); g.setColour(panel);g.fillRoundedRectangle(bounds,12.0f);
 auto r=plotArea();g.setColour(grid);
 for(int i=0;i<=4;++i)g.drawHorizontalLine((int)(r.getY()+r.getHeight()*i/4.0f),r.getX(),r.getRight());
 for(int i=0;i<=8;++i)g.drawVerticalLine((int)(r.getX()+r.getWidth()*i/8.0f),r.getY(),r.getBottom());
 g.setColour(muted);g.setFont(10.0f);g.drawText("AMPLITUDE",8,5,85,16,juce::Justification::left);
 auto a=attackPoint(),d=decayPoint(),rel=releasePoint();juce::Path p;p.startNewSubPath(r.getX(),r.getBottom());p.lineTo(a);p.lineTo(d);p.lineTo(rel);p.lineTo(r.getRight(),r.getBottom());
 auto fill=p;fill.lineTo(r.getX(),r.getBottom());g.setColour(accent.withAlpha(0.13f));g.fillPath(fill);g.setColour(accent);g.strokePath(p,juce::PathStrokeType(2.8f));
 for(auto q:{a,d,rel}){g.setColour(ink);g.fillEllipse(q.x-5,q.y-5,10,10);g.setColour(accent);g.drawEllipse(q.x-5,q.y-5,10,10,2.0f);}
 const char* names[]={"A","D","S","R"};juce::Point<float> pts[]={a,d,d,rel};
 g.setColour(muted);g.setFont(10.0f);for(int i=0;i<4;++i)g.drawText(names[i],(int)pts[i].x-10,(int)r.getBottom()+8,20,14,juce::Justification::centred);
}
void EnvelopeGraph::mouseDown(const juce::MouseEvent& e) {
 auto p=e.position;auto near=[p](juce::Point<float> q){return p.getDistanceFrom(q)<20.0f;};
 if(near(attackPoint()))selected=attackHandle;else if(near(decayPoint()))selected=decayHandle;else if(near(releasePoint()))selected=releaseHandle;else selected=none;
}
void EnvelopeGraph::mouseDrag(const juce::MouseEvent& e) {
 if(selected==none)return;auto r=plotArea();float x=juce::jlimit(0.0f,1.0f,(e.position.x-r.getX())/r.getWidth());
 float y=juce::jlimit(0.0f,1.0f,1.0f-(e.position.y-r.getY())/r.getHeight());
 if(selected==attackHandle)setParam("attack",juce::jmap(juce::jlimit(0.04f,0.35f,x),0.04f,0.35f,1.0f,5000.0f));
 else if(selected==decayHandle){float a=processor.parameters.getRawParameterValue("attack")->load();float total=juce::jmap(juce::jlimit(0.08f,0.72f,x),0.08f,0.72f,2.0f,10000.0f);setParam("decay",juce::jlimit(1.0f,5000.0f,total-a));setParam("sustain",y*100.0f);}
 else setParam("release",juce::jmap(juce::jlimit(0.78f,0.98f,x),0.78f,0.98f,1.0f,5000.0f));
 repaint();
}

ADSRAudioProcessorEditor::ADSRAudioProcessorEditor(ADSRAudioProcessor& p):AudioProcessorEditor(&p),processor(p),graph(p) {
 setSize(700,620);setResizable(true,true);setResizeLimits(620,600,900,800);
 title.setText("ADSR",juce::dontSendNotification);title.setFont(juce::Font(juce::FontOptions(29.0f,juce::Font::bold)));title.setColour(juce::Label::textColourId,ink);
 subtitle.setText("CRAZYDECKS LAB  /  SAMPLE ENVELOPE SHAPER",juce::dontSendNotification);subtitle.setFont(juce::Font(juce::FontOptions(11.0f)));subtitle.setColour(juce::Label::textColourId,muted);
 version.setText("v0.4.0",juce::dontSendNotification);version.setFont(juce::Font(juce::FontOptions(12.0f,juce::Font::bold)));version.setColour(juce::Label::textColourId,accent);version.setJustificationType(juce::Justification::centredRight);
 for(auto* l:{&inputLabel,&triggerLabel}){l->setFont(juce::Font(juce::FontOptions(10.0f,juce::Font::bold)));l->setColour(juce::Label::textColourId,muted);}
 inputLabel.setText("INPUT",juce::dontSendNotification);triggerLabel.setText("TRIGGER",juce::dontSendNotification);
 addAndMakeVisible(title);addAndMakeVisible(subtitle);addAndMakeVisible(version);addAndMakeVisible(graph);addAndMakeVisible(inputLabel);addAndMakeVisible(triggerLabel);
 setupSlider(attack,attackLabel,"ATTACK");setupSlider(decay,decayLabel,"DECAY");setupSlider(sustain,sustainLabel,"SUSTAIN");setupSlider(release,releaseLabel,"RELEASE");setupSlider(threshold,thresholdLabel,"THRESHOLD");
 threshold.setSliderStyle(juce::Slider::LinearHorizontal);threshold.setTextBoxStyle(juce::Slider::TextBoxRight,false,64,20);
 auto& s=processor.parameters;attackAttachment=std::make_unique<Attachment>(s,"attack",attack);decayAttachment=std::make_unique<Attachment>(s,"decay",decay);sustainAttachment=std::make_unique<Attachment>(s,"sustain",sustain);releaseAttachment=std::make_unique<Attachment>(s,"release",release);thresholdAttachment=std::make_unique<Attachment>(s,"threshold",threshold);
 startTimerHz(30);
}
void ADSRAudioProcessorEditor::setupSlider(juce::Slider& s,juce::Label& l,const juce::String& name) {
 l.setText(name,juce::dontSendNotification);l.setJustificationType(juce::Justification::centred);l.setFont(juce::Font(juce::FontOptions(10.0f,juce::Font::bold)));l.setColour(juce::Label::textColourId,muted);addAndMakeVisible(l);
 s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);s.setTextBoxStyle(juce::Slider::TextBoxBelow,false,86,20);
 s.setColour(juce::Slider::rotarySliderFillColourId,accent);s.setColour(juce::Slider::rotarySliderOutlineColourId,grid);s.setColour(juce::Slider::thumbColourId,ink);
 s.setColour(juce::Slider::textBoxTextColourId,ink);s.setColour(juce::Slider::textBoxBackgroundColourId,panel2);s.setColour(juce::Slider::textBoxOutlineColourId,panel2);addAndMakeVisible(s);
}
void ADSRAudioProcessorEditor::paint(juce::Graphics& g) {
 g.fillAll(bg);g.setColour(accent);g.fillRoundedRectangle(24.0f,73.0f,46.0f,3.0f,1.5f);
 g.setColour(panel);g.fillRoundedRectangle(meterBounds.toFloat(),5.0f);
 auto inner=meterBounds.reduced(2);float level=juce::jlimit(0.0f,1.0f,processor.getInputLevel());
 g.setColour(accent);g.fillRoundedRectangle((float)inner.getX(),(float)inner.getY(),inner.getWidth()*level,(float)inner.getHeight(),3.0f);
 const bool active=processor.getTriggerActivity()>0.05f;g.setColour(active?accent:panel2);g.fillEllipse((float)getWidth()-48.0f,46.0f,10.0f,10.0f);
 g.setColour(muted);g.setFont(10.0f);g.drawText(active?"HIT":"READY",getWidth()-91,43,38,16,juce::Justification::right);
}
void ADSRAudioProcessorEditor::timerCallback(){repaint();}
void ADSRAudioProcessorEditor::resized() {
 auto w=getWidth();title.setBounds(24,12,180,38);subtitle.setBounds(26,48,430,18);version.setBounds(w-110,16,80,24);
 inputLabel.setBounds(24,79,48,16);meterBounds={76,82,w-170,12};triggerLabel.setBounds(w-83,79,60,16);
 graph.setBounds(24,108,w-48,245);
 juce::Slider* sliders[]={&attack,&decay,&sustain,&release};juce::Label* labels[]={&attackLabel,&decayLabel,&sustainLabel,&releaseLabel};
 const int areaW=w-48,slot=areaW/4,top=370;
 for(int i=0;i<4;++i){int x=24+i*slot;labels[i]->setBounds(x,top,slot,18);sliders[i]->setBounds(x+4,top+18,slot-8,150);}
 thresholdLabel.setBounds(24,535,100,16);threshold.setBounds(120,532,w-144,34);
}
