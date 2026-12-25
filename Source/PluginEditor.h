#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

//==============================================================================
class ReTuneLookAndFeel : public juce::LookAndFeel_V4
{
public:
    ReTuneLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h,
                           float pos, float start, float end, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    juce::Label* createSliderTextBox (juce::Slider&) override;

    static const juce::Colour bg, panel, panelEdge, accent, text, dim, track;
};

//==============================================================================
class PitchDisplay : public juce::Component
{
public:
    void update (bool voiced, float inMidi, float targetMidi, float outMidi);
    void paint (juce::Graphics&) override;

private:
    bool voiced = false;
    float inMidi = 0, target = 0, outMidi = 0;
    float shownIn = 0, shownOut = 0;   // smoothed deviation in cents
    float alpha = 0;                   // fade when voice stops
};

//==============================================================================
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState&, const juce::String& paramId, const juce::String& title, double defaultValue);
    void resized() override;

    juce::Slider slider;
    juce::Label  label;

private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

//==============================================================================
class ReTuneEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ReTuneEditor (ReTuneProcessor&);
    ~ReTuneEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    ReTuneProcessor& proc;
    ReTuneLookAndFeel lnf;

    juce::ComboBox keyBox, scaleBox;
    juce::Label keyLabel, scaleLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> keyAtt, scaleAtt;

    PitchDisplay display;
    Knob retune, humanize, shift, fine, mix;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReTuneEditor)
};
