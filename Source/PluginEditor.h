#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

//==============================================================================
// Look: klinkam.xyz (Pantone 2728 blue, white ink, Doto + Pixelify Sans)
// inside a Windows 98 style window frame.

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
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
    void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>& area, bool isSeparator, bool isActive,
                            bool isHighlighted, bool isTicked, bool hasSubMenu, const juce::String& text,
                            const juce::String& shortcutKeyText, const juce::Drawable* icon,
                            const juce::Colour* textColour) override;
    int getPopupMenuBorderSize() override { return 2; }
    juce::Label* createSliderTextBox (juce::Slider&) override;
    juce::Font getLabelFont (juce::Label&) override;

    // Site tokens (src/styles/global.css on klinkam.xyz)
    static const juce::Colour paper, ink, muted, rule, thread, wash;
    // Windows 98 chrome
    static const juce::Colour face, light, shadow, darkShadow, hilite;

    // Fonts: Doto for big dot-matrix type, Pixelify Sans for everything else
    static juce::Font pixel (float height);
    static juce::Font text (float height, bool bold = false);
    // Pixelify on its own pixel grid (11 font pixels per em), so it renders crisp:
    // scale 1.5 = 3 screen pixels per font pixel on Retina
    static juce::Font crisp (float pixelsPerFontPixel, bool bold = false);

    // "RE|TUNE" with a drawn divider: the font's own | reads as an I
    static void drawWordmark (juce::Graphics&, juce::Rectangle<int> area, const juce::Font&,
                              juce::Colour letters, juce::Colour bar, bool dotted);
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
    void paintFrame (juce::Graphics&);
    void paintStatusBar (juce::Graphics&);

    ReTuneProcessor& proc;
    ReTuneLookAndFeel lnf;
    juce::Image logo;
    double lastRate = -1.0;

    juce::Rectangle<int> titleBar, client, statusBar, logoArea, wordmarkArea;

    juce::ComboBox keyBox, scaleBox;
    juce::Label keyLabel, scaleLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> keyAtt, scaleAtt;

    PitchDisplay display;
    Knob retune, humanize, shift, fine, mix;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReTuneEditor)
};
