#pragma once

#include "PluginProcessor.h"

class OctoPunchEditor : public juce::AudioProcessorEditor
{
public:
    explicit OctoPunchEditor (OctoPunchProcessor&);
    ~OctoPunchEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    OctoPunchProcessor& processor;

    struct Knob
    {
        juce::Slider slider;
        juce::Label  label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    struct Section
    {
        juce::String title;
        juce::ToggleButton toggle;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> toggleAttachment;
        std::vector<std::unique_ptr<Knob>> knobs;
    };

    std::vector<std::unique_ptr<Section>> sections;

    // Barre du bas : mix + sortie
    std::unique_ptr<Knob> mixKnob, outKnob;

    Section& addSection (const juce::String& title, const juce::String& toggleParamID);
    void addKnobTo (Section&, const juce::String& paramID, const juce::String& text);
    std::unique_ptr<Knob> makeKnob (const juce::String& paramID, const juce::String& text, bool horizontal);
    void styleSlider (juce::Slider&, bool horizontal);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OctoPunchEditor)
};
