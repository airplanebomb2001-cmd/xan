#include "PluginEditor.h"

BatzlabAudioProcessorEditor::BatzlabAudioProcessorEditor(BatzlabAudioProcessor& p)
 : AudioProcessorEditor(&p), audioProcessor(p)
{
    const std::array<std::pair<const char*, const char*>, 9> controls {{
        { "drive", "DRIVE" }, { "crush", "CRUSH" }, { "cutoff", "FILTER" },
        { "delay", "DELAY" }, { "feedback", "FEEDBACK" }, { "reverb", "REVERB" },
        { "width", "WIDTH" }, { "mix", "WET" }, { "output", "OUTPUT" }
    }};
    for (auto [id, title] : controls)
    {
        auto* s = sliders.add(new juce::Slider());
        s->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 18);
        s->setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xffff315b));
        s->setColour(juce::Slider::thumbColourId, juce::Colour(0xffffdce4));
        addAndMakeVisible(s);
        auto* l = labels.add(new juce::Label());
        l->setText(title, juce::dontSendNotification);
        l->setJustificationType(juce::Justification::centred);
        l->setColour(juce::Label::textColourId, juce::Colours::white);
        addAndMakeVisible(l);
        attachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            audioProcessor.parameters, id, *s));
    }
    setSize(600, 390);
}

void BatzlabAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff111116));
    g.setColour(juce::Colour(0xffff315b));
    g.fillRect(0, 0, getWidth(), 5);
    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(juce::FontOptions(30.0f, juce::Font::bold)));
    g.drawText("BATZLAB", 20, 15, 250, 42, juce::Justification::left);
    g.setColour(juce::Colour(0xffa8a8b3));
    g.setFont(juce::Font(12.0f));
    g.drawText("MULTI FX  /  XAN AUDIO", 23, 53, 240, 20, juce::Justification::left);
}

void BatzlabAudioProcessorEditor::resized()
{
    const int top = 95;
    const int cellW = getWidth() / 3;
    const int cellH = 95;
    for (int i = 0; i < sliders.size(); ++i)
    {
        const int row = i / 3;
        const int col = i % 3;
        const int x = col * cellW;
        const int y = top + row * cellH;
        labels[i]->setBounds(x + 10, y, cellW - 20, 20);
        sliders[i]->setBounds(x + 12, y + 17, cellW - 24, 76);
    }
}
