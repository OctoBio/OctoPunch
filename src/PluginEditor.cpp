#include "PluginEditor.h"

namespace
{
    const juce::Colour bgTop     (0xff17181a);
    const juce::Colour bgBottom  (0xff101113);
    const juce::Colour accent    (0xffe8a13c);
    const juce::Colour textMain  (0xffe6e1d8);
    const juce::Colour textDim   (0xff8a8578);
    const juce::Colour lineCol   (0xff2b2c2e);
}

OctoPunchEditor::OctoPunchEditor (OctoPunchProcessor& p)
    : AudioProcessorEditor (p), processor (p)
{
    auto& sPunch = addSection ("PUNCH", "punchOn");
    addKnobTo (sPunch, "attack",  "ATTAQUE");
    addKnobTo (sPunch, "sustain", "SUSTAIN");

    auto& sFrappe = addSection ("FRAPPE", "frappeOn");
    addKnobTo (sFrappe, "sens",  "SENSIBILITE");
    addKnobTo (sFrappe, "click", "CLIC");
    addKnobTo (sFrappe, "sub",   "SUB");

    auto& sCorps = addSection ("CORPS", "corpsOn");
    addKnobTo (sCorps, "gros",  "GROS");
    addKnobTo (sCorps, "brill", "BRILLANCE");

    auto& sTexture = addSection ("TEXTURE", "textureOn");
    addKnobTo (sTexture, "chaleur", "CHALEUR");
    addKnobTo (sTexture, "crush",   "CRUSH");
    addKnobTo (sTexture, "wow",     "WOW");
    addKnobTo (sTexture, "souffle", "SOUFFLE");

    mixKnob = makeKnob ("mix",    "MIX",    true);
    outKnob = makeKnob ("output", "SORTIE", true);

    setSize (720, 560);
}

void OctoPunchEditor::styleSlider (juce::Slider& s, bool horizontal)
{
    if (horizontal)
    {
        s.setSliderStyle (juce::Slider::LinearHorizontal);
        s.setTextBoxStyle (juce::Slider::TextBoxRight, false, 58, 18);
    }
    else
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 62, 16);
    }

    s.setColour (juce::Slider::rotarySliderFillColourId,    accent);
    s.setColour (juce::Slider::rotarySliderOutlineColourId, lineCol);
    s.setColour (juce::Slider::trackColourId,               accent.withAlpha (0.8f));
    s.setColour (juce::Slider::backgroundColourId,          lineCol);
    s.setColour (juce::Slider::thumbColourId,               textMain);
    s.setColour (juce::Slider::textBoxTextColourId,         textDim);
    s.setColour (juce::Slider::textBoxOutlineColourId,      juce::Colours::transparentBlack);
}

std::unique_ptr<OctoPunchEditor::Knob> OctoPunchEditor::makeKnob (const juce::String& paramID,
                                                                  const juce::String& text,
                                                                  bool horizontal)
{
    auto knob = std::make_unique<Knob>();
    styleSlider (knob->slider, horizontal);
    addAndMakeVisible (knob->slider);

    knob->label.setText (text, juce::dontSendNotification);
    knob->label.setJustificationType (horizontal ? juce::Justification::centredLeft
                                                 : juce::Justification::centred);
    knob->label.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    knob->label.setColour (juce::Label::textColourId, textDim);
    addAndMakeVisible (knob->label);

    knob->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, paramID, knob->slider);

    return knob;
}

OctoPunchEditor::Section& OctoPunchEditor::addSection (const juce::String& title,
                                                       const juce::String& toggleParamID)
{
    auto section = std::make_unique<Section>();
    section->title = title;

    section->toggle.setButtonText ("");
    section->toggle.setColour (juce::ToggleButton::tickColourId, accent);
    section->toggle.setColour (juce::ToggleButton::tickDisabledColourId, lineCol);
    addAndMakeVisible (section->toggle);

    section->toggleAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, toggleParamID, section->toggle);

    sections.push_back (std::move (section));
    return *sections.back();
}

void OctoPunchEditor::addKnobTo (Section& section, const juce::String& paramID, const juce::String& text)
{
    section.knobs.push_back (makeKnob (paramID, text, false));
}

void OctoPunchEditor::paint (juce::Graphics& g)
{
    g.setGradientFill (juce::ColourGradient (bgTop, 0.0f, 0.0f,
                                             bgBottom, 0.0f, (float) getHeight(), false));
    g.fillAll();

    // Titre
    g.setColour (textMain);
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawText ("OCTOPUNCH", 20, 14, 300, 26, juce::Justification::centredLeft);

    g.setColour (textDim);
    g.setFont (juce::FontOptions (11.0f));
    g.drawText ("rendre l'acoustique percutant", 20, 40, 400, 14, juce::Justification::centredLeft);

    const int cols = (int) sections.size();
    const int colW = getWidth() / juce::jmax (1, cols);
    const int top = 64;
    const int bottom = getHeight() - 80;

    // Separations verticales + titres de sections
    for (int c = 0; c < cols; ++c)
    {
        if (c > 0)
        {
            g.setColour (lineCol);
            g.drawLine ((float) (c * colW), (float) top + 6.0f, (float) (c * colW), (float) bottom - 6.0f, 1.0f);
        }

        g.setColour (textMain);
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.drawText (sections[(size_t) c]->title,
                    c * colW, top + 4, colW, 20, juce::Justification::centred);
    }

    // Ligne au-dessus de la barre du bas
    g.setColour (lineCol);
    g.drawLine (16.0f, (float) bottom, (float) getWidth() - 16.0f, (float) bottom, 1.0f);
}

void OctoPunchEditor::resized()
{
    const int cols = (int) sections.size();
    if (cols == 0) return;

    const int colW = getWidth() / cols;
    const int top = 64;
    const int bottom = getHeight() - 80;
    const int headerH = 28;

    for (int c = 0; c < cols; ++c)
    {
        auto& section = *sections[(size_t) c];

        // Interrupteur ON/OFF sous le titre
        section.toggle.setBounds (c * colW + colW / 2 - 12, top + headerH, 24, 22);

        const int knobsTop = top + headerH + 26;
        const int areaH = bottom - knobsTop;
        const int n = (int) section.knobs.size();
        const int cellH = areaH / juce::jmax (1, n);

        for (int k = 0; k < n; ++k)
        {
            juce::Rectangle<int> cell (c * colW, knobsTop + k * cellH, colW, cellH);
            auto labelArea = cell.removeFromTop (16);
            section.knobs[(size_t) k]->label.setBounds (labelArea);
            section.knobs[(size_t) k]->slider.setBounds (cell.reduced (10, 2));
        }
    }

    // Barre du bas : mix a gauche, sortie a droite
    const int barY = getHeight() - 70;
    const int half = getWidth() / 2;

    mixKnob->label.setBounds (24, barY, 40, 40);
    mixKnob->slider.setBounds (68, barY, half - 90, 40);

    outKnob->label.setBounds (half + 24, barY, 54, 40);
    outKnob->slider.setBounds (half + 80, barY, half - 100, 40);
}
