#include "PluginEditor.h"

using namespace juce;

//==============================================================================
// Palette

const Colour ReTuneLookAndFeel::bg        { 0xff15171c };
const Colour ReTuneLookAndFeel::panel     { 0xff1d2027 };
const Colour ReTuneLookAndFeel::panelEdge { 0xff2a2e37 };
const Colour ReTuneLookAndFeel::accent    { 0xff5ad6c3 };
const Colour ReTuneLookAndFeel::text      { 0xffe7e9ee };
const Colour ReTuneLookAndFeel::dim       { 0xff858b99 };
const Colour ReTuneLookAndFeel::track     { 0xff30343e };

static Font uiFont (float size, bool bold = false)
{
    return Font (FontOptions (size, bold ? Font::bold : Font::plain));
}

static String midiToName (int midi)
{
    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return String (names[((midi % 12) + 12) % 12]) + String (midi / 12 - 1);
}

//==============================================================================
ReTuneLookAndFeel::ReTuneLookAndFeel()
{
    setColour (ResizableWindow::backgroundColourId, bg);
    setColour (ComboBox::backgroundColourId, panel);
    setColour (ComboBox::textColourId, text);
    setColour (ComboBox::outlineColourId, panelEdge);
    setColour (ComboBox::arrowColourId, dim);
    setColour (PopupMenu::backgroundColourId, panel);
    setColour (PopupMenu::textColourId, text);
    setColour (PopupMenu::highlightedBackgroundColourId, accent.withAlpha (0.25f));
    setColour (PopupMenu::highlightedTextColourId, text);
    setColour (Label::textColourId, text);
    setColour (Slider::textBoxTextColourId, text);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (Slider::textBoxHighlightColourId, accent.withAlpha (0.3f));
    setColour (TextEditor::backgroundColourId, panel);
    setColour (TextEditor::textColourId, text);
    setColour (TextEditor::highlightColourId, accent.withAlpha (0.3f));
    setColour (TextEditor::outlineColourId, Colours::transparentBlack);
    setColour (TextEditor::focusedOutlineColourId, accent);
    setColour (CaretComponent::caretColourId, accent);
}

void ReTuneLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h,
                                        float pos, float start, float end, Slider& s)
{
    const auto bounds = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.0f);
    const float radius = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float lineW = 4.0f;
    const float arcR = radius - lineW * 0.5f;

    // background track
    Path trackArc;
    trackArc.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, start, end, true);
    g.setColour (track);
    g.strokePath (trackArc, PathStrokeType (lineW, PathStrokeType::curved, PathStrokeType::rounded));

    // value arc — bipolar knobs fill from the top centre
    const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
    const float angle = start + pos * (end - start);
    const float from = bipolar ? (start + end) * 0.5f : start;

    if (std::abs (angle - from) > 0.001f)
    {
        Path valueArc;
        valueArc.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, jmin (from, angle), jmax (from, angle), true);
        g.setColour (s.isEnabled() ? accent : dim);
        g.strokePath (valueArc, PathStrokeType (lineW, PathStrokeType::curved, PathStrokeType::rounded));
    }

    // knob body
    const float bodyR = arcR - 8.0f;
    g.setColour (panel.brighter (0.06f));
    g.fillEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2, bodyR * 2);
    g.setColour (panelEdge.brighter (0.1f));
    g.drawEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2, bodyR * 2, 1.0f);

    // pointer
    const auto tip  = centre.getPointOnCircumference (bodyR - 5.0f, angle);
    const auto tail = centre.getPointOnCircumference (bodyR * 0.35f, angle);
    g.setColour (text);
    g.drawLine ({ tail, tip }, 2.5f);
}

void ReTuneLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    const auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (panel);
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (box.hasKeyboardFocus (false) || box.isMouseOver() ? accent.withAlpha (0.6f) : panelEdge);
    g.drawRoundedRectangle (r, 6.0f, 1.0f);

    // chevron
    const float cx = (float) w - 16.0f, cy = (float) h * 0.5f;
    Path p;
    p.startNewSubPath (cx - 4.0f, cy - 2.0f);
    p.lineTo (cx, cy + 2.5f);
    p.lineTo (cx + 4.0f, cy - 2.0f);
    g.setColour (dim);
    g.strokePath (p, PathStrokeType (1.6f, PathStrokeType::curved, PathStrokeType::rounded));
}

void ReTuneLookAndFeel::positionComboBoxText (ComboBox& box, Label& label)
{
    label.setBounds (10, 1, box.getWidth() - 34, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

Font ReTuneLookAndFeel::getComboBoxFont (ComboBox&)  { return uiFont (14.5f); }
Font ReTuneLookAndFeel::getPopupMenuFont()           { return uiFont (14.5f); }

Label* ReTuneLookAndFeel::createSliderTextBox (Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (uiFont (13.0f));
    l->setColour (Label::textColourId, text);
    l->setColour (Label::outlineColourId, Colours::transparentBlack);
    l->setColour (Label::backgroundColourId, Colours::transparentBlack);
    l->setJustificationType (Justification::centred);
    return l;
}

//==============================================================================
void PitchDisplay::update (bool v, float in, float tgt, float out)
{
    voiced = v;
    if (voiced)
    {
        inMidi = in; target = tgt; outMidi = out;
        const float inDev  = jlimit (-50.0f, 50.0f, (in - tgt) * 100.0f);
        const float outDev = jlimit (-50.0f, 50.0f, (out - tgt) * 100.0f);
        shownIn  += 0.45f * (inDev  - shownIn);
        shownOut += 0.45f * (outDev - shownOut);
        alpha = jmin (1.0f, alpha + 0.35f);
    }
    else
    {
        alpha = jmax (0.0f, alpha - 0.08f);
    }
    repaint();
}

void PitchDisplay::paint (Graphics& g)
{
    using L = ReTuneLookAndFeel;
    auto r = getLocalBounds().toFloat();

    g.setColour (L::panel);
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (L::panelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);

    auto inner = r.reduced (22.0f, 16.0f);

    // --- left: big note name
    auto noteArea = inner.removeFromLeft (150.0f);
    const int note = roundToInt (target);
    g.setFont (uiFont (54.0f, true));
    g.setColour (alpha > 0.01f ? L::text.withAlpha (0.25f + 0.75f * alpha) : L::dim.withAlpha (0.5f));
    g.drawText (alpha > 0.01f ? midiToName (note) : String (CharPointer_UTF8 ("\xe2\x80\x94")),
                noteArea.removeFromTop (noteArea.getHeight() * 0.72f), Justification::centredLeft);

    g.setFont (uiFont (12.5f));
    g.setColour (L::dim);
    String sub = "No input";
    if (alpha > 0.01f)
    {
        const int cents = roundToInt ((inMidi - target) * 100.0f);
        sub = "Sung " + String (cents >= 0 ? "+" : "") + String (cents) + " ct";
    }
    g.drawText (sub, noteArea, Justification::topLeft);

    // --- right: tuner meter, -50..+50 cents around the target note
    inner.removeFromLeft (16.0f);
    auto meter = inner.withSizeKeepingCentre (inner.getWidth(), 64.0f);
    auto labels = meter.removeFromBottom (16.0f);
    const float midY = meter.getCentreY();
    auto xFor = [&] (float cents) { return meter.getX() + (cents + 50.0f) / 100.0f * meter.getWidth(); };

    // ticks
    for (int c = -50; c <= 50; c += 10)
    {
        const float x = xFor ((float) c);
        const float len = (c == 0) ? 22.0f : (c % 50 == 0 ? 14.0f : 8.0f);
        g.setColour (c == 0 ? L::dim : L::track.brighter (0.15f));
        g.fillRect (x - (c == 0 ? 1.0f : 0.5f), midY - len * 0.5f, c == 0 ? 2.0f : 1.0f, len);
    }

    g.setFont (uiFont (11.0f));
    g.setColour (L::dim);
    g.drawText ("-50", labels.withWidth (40.0f).withX (xFor (-50) - 20.0f), Justification::centred);
    g.drawText ("0",   labels.withWidth (40.0f).withX (xFor (0) - 20.0f),   Justification::centred);
    g.drawText ("+50", labels.withWidth (40.0f).withX (xFor (50) - 20.0f),  Justification::centred);

    if (alpha > 0.01f)
    {
        // sung pitch: hollow ring
        const float xi = xFor (shownIn);
        g.setColour (L::dim.withAlpha (alpha));
        g.drawEllipse (xi - 7.0f, midY - 7.0f, 14.0f, 14.0f, 2.0f);

        // corrected pitch: solid accent bar
        const float xo = xFor (shownOut);
        g.setColour (L::accent.withAlpha (alpha));
        g.fillRoundedRectangle (xo - 2.5f, midY - 16.0f, 5.0f, 32.0f, 2.5f);
    }

    // legend
    auto legend = r.reduced (22.0f, 12.0f).removeFromTop (14.0f).removeFromRight (190.0f);
    g.setFont (uiFont (11.5f));
    g.setColour (L::dim);
    g.drawEllipse (legend.getX() + 2.0f, legend.getCentreY() - 4.0f, 8.0f, 8.0f, 1.5f);
    g.drawText ("Your voice", legend.withTrimmedLeft (15.0f), Justification::centredLeft);
    g.setColour (L::accent);
    g.fillRoundedRectangle (legend.getX() + 96.0f, legend.getCentreY() - 6.0f, 3.0f, 12.0f, 1.5f);
    g.setColour (L::dim);
    g.drawText ("Output", legend.withTrimmedLeft (106.0f), Justification::centredLeft);
}

//==============================================================================
Knob::Knob (AudioProcessorValueTreeState& state, const String& paramId, const String& title, double defaultValue)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::TextBoxBelow, false, 90, 20);
    slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    slider.setDoubleClickReturnValue (true, defaultValue);   // double-click resets
    slider.setPopupDisplayEnabled (false, false, nullptr);
    slider.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    slider.setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    slider.setColour (Slider::textBoxTextColourId, ReTuneLookAndFeel::text);
    addAndMakeVisible (slider);

    label.setText (title.toUpperCase(), dontSendNotification);
    label.setJustificationType (Justification::centred);
    label.setFont (uiFont (11.5f, true));
    label.setColour (Label::textColourId, ReTuneLookAndFeel::dim);
    addAndMakeVisible (label);

    attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (state, paramId, slider);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (18));
    slider.setBounds (r);
}

//==============================================================================
ReTuneEditor::ReTuneEditor (ReTuneProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      retune   (p.apvts, "retune",   "Retune Speed", 20.0),
      humanize (p.apvts, "humanize", "Humanize",     0.0),
      shift    (p.apvts, "shift",    "Shift",        0.0),
      fine     (p.apvts, "fine",     "Fine",         0.0),
      mix      (p.apvts, "mix",      "Mix",          100.0)
{
    setLookAndFeel (&lnf);

    auto setupBox = [this] (ComboBox& box, Label& lab, const String& paramId, const String& title,
                            std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment>& att)
    {
        if (auto* param = dynamic_cast<AudioParameterChoice*> (proc.apvts.getParameter (paramId)))
            box.addItemList (param->choices, 1);
        addAndMakeVisible (box);
        att = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, paramId, box);

        lab.setText (title.toUpperCase(), dontSendNotification);
        lab.setFont (uiFont (11.5f, true));
        lab.setColour (Label::textColourId, ReTuneLookAndFeel::dim);
        lab.setJustificationType (Justification::centredLeft);
        addAndMakeVisible (lab);
    };

    setupBox (keyBox,   keyLabel,   "key",   "Key",   keyAtt);
    setupBox (scaleBox, scaleLabel, "scale", "Scale", scaleAtt);

    addAndMakeVisible (display);
    for (auto* k : { &retune, &humanize, &shift, &fine, &mix })
        addAndMakeVisible (k);

    retune.slider.setTooltip ("How fast notes snap to pitch. Instant = robotic hard-tune.");

    setSize (660, 410);
    startTimerHz (30);
}

ReTuneEditor::~ReTuneEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void ReTuneEditor::timerCallback()
{
    auto& e = proc.engine;
    display.update (e.displayVoiced.load(), e.displayInputMidi.load(),
                    e.displayTargetMidi.load(), e.displayOutputMidi.load());
}

void ReTuneEditor::paint (Graphics& g)
{
    g.fillAll (ReTuneLookAndFeel::bg);

    // wordmark
    auto header = getLocalBounds().reduced (24, 0).removeFromTop (76).withTrimmedTop (14).withHeight (48);
    g.setFont (uiFont (22.0f, true));
    g.setColour (ReTuneLookAndFeel::text);
    g.drawText ("Re-Tune", header.removeFromLeft (130), Justification::centredLeft);
    g.setColour (ReTuneLookAndFeel::accent);
    const float nameW = GlyphArrangement::getStringWidth (uiFont (22.0f, true), "Re-Tune");
    g.fillEllipse (24.0f + nameW + 6.0f, 32.0f, 7.0f, 7.0f);

    // divider lines between knob groups
    const auto kb = retune.getBounds().getUnion (mix.getBounds());
    g.setColour (ReTuneLookAndFeel::panelEdge);
    for (auto* k : { &humanize, &fine })
    {
        const float x = (float) k->getRight() + 0.5f;
        g.drawVerticalLine ((int) x, (float) kb.getY() + 22.0f, (float) kb.getBottom() - 26.0f);
    }
}

void ReTuneEditor::resized()
{
    auto r = getLocalBounds().reduced (24, 0);

    // header: key + scale on the right
    // header: small caption above each selector, selectors on the right
    auto header = r.removeFromTop (76);
    auto scaleCol = header.removeFromRight (190);
    header.removeFromRight (12);
    auto keyCol = header.removeFromRight (84);

    for (auto [col, box, lab] : { std::tuple { keyCol, &keyBox, &keyLabel },
                                  std::tuple { scaleCol, &scaleBox, &scaleLabel } })
    {
        col.removeFromTop (14);
        lab->setBounds (col.removeFromTop (16).withTrimmedLeft (2));
        box->setBounds (col.removeFromTop (32));
    }

    // pitch display
    display.setBounds (r.removeFromTop (150));
    r.removeFromTop (18);

    // knobs
    auto knobs = r.removeFromTop (150);
    const int w = knobs.getWidth() / 5;
    for (auto* k : { &retune, &humanize, &shift, &fine, &mix })
        k->setBounds (knobs.removeFromLeft (w).reduced (6, 0));
}
