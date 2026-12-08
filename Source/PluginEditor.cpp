#include "PluginEditor.h"

namespace
{
    constexpr juce::uint32 bg = 0xff17191d;
    constexpr juce::uint32 panel = 0xff22262c;
    constexpr juce::uint32 accent = 0xffff8a35;
    constexpr juce::uint32 text = 0xfff1eee9;
    constexpr juce::uint32 muted = 0xff9ca3ad;
}

EnvelopeGraph::EnvelopeGraph(ADSRAudioProcessor& p) : processor(p) {}

juce::Rectangle<float> EnvelopeGraph::plotArea() const
{
    return getLocalBounds().toFloat().reduced(28.0f, 22.0f);
}

juce::Point<float> EnvelopeGraph::attackPoint() const
{
    auto r = plotArea();
    const float a = processor.parameters.getRawParameterValue("attack")->load();
    return { r.getX() + juce::jmap(a, 1.0f, 5000.0f, 0.02f, 0.42f) * r.getWidth(),
             r.getY() };
}
juce::Point<float> EnvelopeGraph::decayPoint() const
{
    auto r = plotArea();
    const float a = processor.parameters.getRawParameterValue("attack")->load();
    const float d = processor.parameters.getRawParameterValue("decay")->load();
    const float x = juce::jmap(a + d, 2.0f, 10000.0f, 0.04f, 0.68f);
    const float s = processor.parameters.getRawParameterValue("sustain")->load() * 0.01f;
    return { r.getX() + x * r.getWidth(), r.getBottom() - s * r.getHeight() };
}
juce::Point<float> EnvelopeGraph::releasePoint() const
{
    auto r = plotArea();
    const float rel = processor.parameters.getRawParameterValue("release")->load();
    return { r.getRight() - juce::jmap(rel, 1.0f, 5000.0f, 0.03f, 0.38f) * r.getWidth(),
             r.getBottom() };
}

void EnvelopeGraph::setParam(const char* id, float value)
{
    if (auto* p = processor.parameters.getParameter(id))
    {
        const auto range = processor.parameters.getParameterRange(id);
        p->beginChangeGesture();
        p->setValueNotifyingHost(range.convertTo0to1(value));
        p->endChangeGesture();
    }
}

void EnvelopeGraph::paint(juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour(juce::Colour(panel));
    g.fillRoundedRectangle(r, 12.0f);
    auto plot = plotArea();

    g.setColour(juce::Colour(0xff343a43));
    for (int i = 0; i <= 4; ++i)
    {
        float y = plot.getY() + plot.getHeight() * i / 4.0f;
        g.drawHorizontalLine((int)y, plot.getX(), plot.getRight());
    }
    for (int i = 0; i <= 8; ++i)
    {
        float x = plot.getX() + plot.getWidth() * i / 8.0f;
        g.drawVerticalLine((int)x, plot.getY(), plot.getBottom());
    }

    auto a = attackPoint();
    auto d = decayPoint();
    auto rel = releasePoint();
    juce::Path path;
    path.startNewSubPath(plot.getX(), plot.getBottom());
    path.lineTo(a);
    path.lineTo(d);
    path.lineTo(rel);
    path.lineTo(plot.getRight(), plot.getBottom());
    g.setColour(juce::Colour(accent).withAlpha(0.16f));
    auto fill = path;
    fill.lineTo(plot.getX(), plot.getBottom());
    g.fillPath(fill);
    g.setColour(juce::Colour(accent));
    g.strokePath(path, juce::PathStrokeType(3.0f));

    for (auto point : { a, d, rel })
    {
        g.setColour(juce::Colour(text));
        g.fillEllipse(point.x - 6.0f, point.y - 6.0f, 12.0f, 12.0f);
        g.setColour(juce::Colour(accent));
        g.drawEllipse(point.x - 6.0f, point.y - 6.0f, 12.0f, 12.0f, 2.0f);
    }

    g.setColour(juce::Colour(muted));
    g.setFont(11.0f);
    g.drawText("DRAG THE POINTS TO SHAPE THE ENVELOPE", getLocalBounds().removeFromTop(20),
               juce::Justification::centred, false);
}

void EnvelopeGraph::mouseDown(const juce::MouseEvent& e)
{
    const auto p = e.position;
    auto near = [p](juce::Point<float> q) { return p.getDistanceFrom(q) < 22.0f; };
    if (near(attackPoint())) selected = attackHandle;
    else if (near(decayPoint())) selected = decayHandle;
    else if (near(releasePoint())) selected = releaseHandle;
    else selected = none;
}

void EnvelopeGraph::mouseDrag(const juce::MouseEvent& e)
{
    if (selected == none) return;
    auto r = plotArea();
    const float x = juce::jlimit(0.0f, 1.0f, (e.position.x - r.getX()) / r.getWidth());
    const float y = juce::jlimit(0.0f, 1.0f, 1.0f - (e.position.y - r.getY()) / r.getHeight());

    if (selected == attackHandle)
        setParam("attack", juce::jmap(juce::jlimit(0.02f, 0.42f, x), 0.02f, 0.42f, 1.0f, 5000.0f));
    else if (selected == decayHandle)
    {
        const float a = processor.parameters.getRawParameterValue("attack")->load();
        const float total = juce::jmap(juce::jlimit(0.04f, 0.68f, x), 0.04f, 0.68f, 2.0f, 10000.0f);
        setParam("decay", juce::jlimit(1.0f, 5000.0f, total - a));
        setParam("sustain", y * 100.0f);
    }
    else if (selected == releaseHandle)
    {
        const float rel = juce::jmap(juce::jlimit(0.03f, 0.38f, 1.0f - x), 0.03f, 0.38f, 1.0f, 5000.0f);
        setParam("release", rel);
    }
    repaint();
}

ADSRAudioProcessorEditor::ADSRAudioProcessorEditor(ADSRAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p), graph(p)
{
    setSize(650, 500);
    title.setText("ADSR", juce::dontSendNotification);
    title.setFont(juce::Font(juce::FontOptions(28.0f, juce::Font::bold)));
    title.setColour(juce::Label::textColourId, juce::Colour(text));
    subtitle.setText("CRAZYDECKS LAB  /  AUDIO-TRIGGERED ENVELOPE", juce::dontSendNotification);
    subtitle.setFont(juce::Font(juce::FontOptions(11.0f)));
    subtitle.setColour(juce::Label::textColourId, juce::Colour(muted));
    addAndMakeVisible(title);
    addAndMakeVisible(subtitle);
    addAndMakeVisible(graph);

    setupSlider(attack, "ATTACK");
    setupSlider(decay, "DECAY");
    setupSlider(sustain, "SUSTAIN", true);
    setupSlider(release, "RELEASE");
    setupSlider(threshold, "TRIGGER dB");

    auto& state = processor.parameters;
    attackAttachment = std::make_unique<Attachment>(state, "attack", attack);
    decayAttachment = std::make_unique<Attachment>(state, "decay", decay);
    sustainAttachment = std::make_unique<Attachment>(state, "sustain", sustain);
    releaseAttachment = std::make_unique<Attachment>(state, "release", release);
    thresholdAttachment = std::make_unique<Attachment>(state, "threshold", threshold);
}

void ADSRAudioProcessorEditor::setupSlider(juce::Slider& s, const juce::String& name, bool percent)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 82, 20);
    s.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(accent));
    s.setColour(juce::Slider::textBoxTextColourId, juce::Colour(text));
    s.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(panel));
    s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(panel));
    addAndMakeVisible(s);
    auto* label = new juce::Label();
    label->setText(name, juce::dontSendNotification);
    label->setJustificationType(juce::Justification::centred);
    label->setColour(juce::Label::textColourId, juce::Colour(muted));
    label->setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    addAndMakeVisible(label);
    // Keep labels owned by the editor via component hierarchy.
    s.getProperties().set("caption", name);
    juce::ignoreUnused(percent);
}

void ADSRAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(bg));
    g.setColour(juce::Colour(accent));
    g.fillRect(24, 76, 44, 3);
}

void ADSRAudioProcessorEditor::resized()
{
    title.setBounds(24, 12, 180, 38);
    subtitle.setBounds(26, 48, 400, 20);
    graph.setBounds(24, 82, getWidth() - 48, 245);

    const int y = 350;
    const int w = (getWidth() - 48) / 5;
    juce::Slider* sliders[] = { &attack, &decay, &sustain, &release, &threshold };
    for (int i = 0; i < 5; ++i)
        sliders[i]->setBounds(24 + i * w, y, w, 130);

    // Position each slider's caption label using a compact caption drawn by the editor.
    // The value text boxes remain attached to each slider.
}
