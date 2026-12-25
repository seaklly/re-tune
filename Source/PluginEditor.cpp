#include "PluginEditor.h"
#include "BinaryData.h"

using namespace juce;

//==============================================================================
// Palette

// klinkam.xyz tokens
const Colour ReTuneLookAndFeel::paper  { 0xff0047bb };   // Pantone 2728 C
const Colour ReTuneLookAndFeel::ink    { 0xffffffff };
const Colour ReTuneLookAndFeel::muted  { 0xffdbe5f5 };
const Colour ReTuneLookAndFeel::rule   { 0xff4c7ecf };
const Colour ReTuneLookAndFeel::thread { 0xffa6bfe7 };
const Colour ReTuneLookAndFeel::wash   { 0xff1456c0 };

// Windows 98 chrome
const Colour ReTuneLookAndFeel::face       { 0xffc0c0c0 };
const Colour ReTuneLookAndFeel::light      { 0xffdfdfdf };
const Colour ReTuneLookAndFeel::shadow     { 0xff808080 };
const Colour ReTuneLookAndFeel::darkShadow { 0xff000000 };
const Colour ReTuneLookAndFeel::hilite     { 0xffffffff };

using L = ReTuneLookAndFeel;

//==============================================================================
// Fonts (embedded; both SIL Open Font License, see Resources/OFL-*.txt)

static Typeface::Ptr dotoFace()
{
    static Typeface::Ptr t = Typeface::createSystemTypefaceFor (BinaryData::DotoBlack_ttf, BinaryData::DotoBlack_ttfSize);
    return t;
}

static Typeface::Ptr pixelifyFace (bool bold)
{
    static Typeface::Ptr regular = Typeface::createSystemTypefaceFor (BinaryData::PixelifySansRegular_ttf, BinaryData::PixelifySansRegular_ttfSize);
    static Typeface::Ptr heavy   = Typeface::createSystemTypefaceFor (BinaryData::PixelifySansBold_ttf, BinaryData::PixelifySansBold_ttfSize);
    return bold ? heavy : regular;
}

Font ReTuneLookAndFeel::pixel (float height)             { return Font (FontOptions (dotoFace()).withHeight (height)); }
Font ReTuneLookAndFeel::text  (float height, bool bold)  { return Font (FontOptions (pixelifyFace (bold)).withHeight (height)); }
// Pixelify's em is 11 font pixels and its JUCE height (ascent + descent) is 1.2 em
Font ReTuneLookAndFeel::crisp (float scale, bool bold)    { return text (11.0f * scale * 1.2f, bold); }

void ReTuneLookAndFeel::drawWordmark (Graphics& g, Rectangle<int> area, const Font& f,
                                      Colour letters, Colour bar, bool dotted)
{
    const float h = f.getHeight();
    const float wRe = GlyphArrangement::getStringWidth (f, "RE");
    const float gap = h * (dotted ? 0.30f : 0.28f);
    const float x0 = (float) area.getX();
    const float cy = (float) area.getCentreY();

    g.setFont (f);
    g.setColour (letters);
    g.drawText ("RE", area, Justification::centredLeft);
    g.drawText ("TUNE", area.withTrimmedLeft (roundToInt (wRe + gap * 2.0f)), Justification::centredLeft);

    // divider: thinner and taller than the letters
    const float bx = x0 + wRe + gap;
    const float top = cy - h * 0.46f, bottom = cy + h * 0.40f;
    g.setColour (bar);
    if (dotted)
    {
        const float d = h * 0.075f, step = d * 1.75f;
        for (float y = top; y <= bottom; y += step)
            g.fillEllipse (bx - d * 0.5f, y, d, d);
    }
    else
    {
        g.fillRect (bx - 1.0f, top, 2.0f, bottom - top);
    }
}

static String midiToName (int midi)
{
    static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    return String (names[((midi % 12) + 12) % 12]) + String (midi / 12 - 1);
}

//==============================================================================
// Windows 98 bevels

static void bevel (Graphics& g, Rectangle<int> r, Colour outerTL, Colour outerBR, Colour innerTL, Colour innerBR)
{
    auto edge = [&g] (Rectangle<int> b, Colour tl, Colour br)
    {
        g.setColour (tl);
        g.fillRect (b.getX(), b.getY(), b.getWidth() - 1, 1);
        g.fillRect (b.getX(), b.getY(), 1, b.getHeight() - 1);
        g.setColour (br);
        g.fillRect (b.getX(), b.getBottom() - 1, b.getWidth(), 1);
        g.fillRect (b.getRight() - 1, b.getY(), 1, b.getHeight());
    };
    edge (r, outerTL, outerBR);
    edge (r.reduced (1), innerTL, innerBR);
}

static void raised (Graphics& g, Rectangle<int> r)   { bevel (g, r, L::light, L::darkShadow, L::hilite, L::shadow); }
static void button (Graphics& g, Rectangle<int> r)   { g.setColour (L::face); g.fillRect (r); bevel (g, r, L::hilite, L::darkShadow, L::light, L::shadow); }
static void sunken (Graphics& g, Rectangle<int> r)   { bevel (g, r, L::shadow, L::hilite, L::darkShadow, L::light); }
static void field  (Graphics& g, Rectangle<int> r)   { g.setColour (L::shadow); g.fillRect (r.getX(), r.getY(), r.getWidth(), 1); g.fillRect (r.getX(), r.getY(), 1, r.getHeight());
                                                       g.setColour (L::hilite); g.fillRect (r.getX(), r.getBottom() - 1, r.getWidth(), 1); g.fillRect (r.getRight() - 1, r.getY(), 1, r.getHeight()); }

//==============================================================================
ReTuneLookAndFeel::ReTuneLookAndFeel()
{
    setDefaultSansSerifTypeface (pixelifyFace (false));

    setColour (ResizableWindow::backgroundColourId, paper);
    setColour (ComboBox::backgroundColourId, ink);
    setColour (ComboBox::textColourId, paper);
    setColour (ComboBox::outlineColourId, ink);
    setColour (ComboBox::arrowColourId, paper);
    setColour (PopupMenu::backgroundColourId, paper);
    setColour (PopupMenu::textColourId, ink);
    setColour (PopupMenu::highlightedBackgroundColourId, ink);
    setColour (PopupMenu::highlightedTextColourId, paper);
    setColour (Label::textColourId, ink);
    setColour (Slider::textBoxTextColourId, ink);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (Slider::textBoxHighlightColourId, ink);
    // Editing a value uses the site's blue-screen highlight: white block, blue letters
    setColour (TextEditor::backgroundColourId, ink);
    setColour (TextEditor::textColourId, paper);
    setColour (TextEditor::highlightColourId, paper.withAlpha (0.25f));
    setColour (TextEditor::highlightedTextColourId, paper);
    setColour (TextEditor::outlineColourId, Colours::transparentBlack);
    setColour (TextEditor::focusedOutlineColourId, Colours::transparentBlack);
    setColour (CaretComponent::caretColourId, paper);
}

// Dot-matrix knob: a ring of dots, lit up to the value, like the Doto type on the site.
void ReTuneLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h,
                                          float pos, float start, float end, Slider& s)
{
    const auto bounds = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
    const float radius = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const bool hot = s.isMouseOverOrDragging();

    const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
    const float angle = start + pos * (end - start);
    const float from = bipolar ? (start + end) * 0.5f : start;
    const float lo = jmin (from, angle), hi = jmax (from, angle);

    // outer ring of dots
    const int numDots = 27;
    const float ringR = radius - 4.0f;
    const float step = (end - start) / (float) (numDots - 1);
    for (int i = 0; i < numDots; ++i)
    {
        const float a = start + (float) i * step;
        const bool lit = a >= lo - step * 0.5f && a <= hi + step * 0.5f && (hi - lo > step * 0.25f || std::abs (a - from) < step * 0.5f);
        const auto p = centre.getPointOnCircumference (ringR, a);
        const float d = lit ? 6.0f : 4.6f;
        g.setColour (lit ? ink : (hot ? thread.withAlpha (0.75f) : rule));
        g.fillEllipse (p.x - d * 0.5f, p.y - d * 0.5f, d, d);
    }

    // inner disc: a flat wash circle with a 1px rule, square-pixel pointer
    const float discR = ringR - 11.0f;
    g.setColour (wash);
    g.fillEllipse (centre.x - discR, centre.y - discR, discR * 2.0f, discR * 2.0f);
    g.setColour (hot ? thread : rule);
    g.drawEllipse (centre.x - discR, centre.y - discR, discR * 2.0f, discR * 2.0f, 1.0f);

    for (int i = 0; i < 4; ++i)
    {
        const auto p = centre.getPointOnCircumference (discR * (0.28f + 0.18f * (float) i), angle);
        const float d = 4.5f;
        g.setColour (ink);
        g.fillRect (p.x - d * 0.5f, p.y - d * 0.5f, d, d);
    }
}

// Combo box: the site's .btn, a white block with blue type, plus a hard
// Win98-style drop shadow in the site's thread colour that presses in on click.
void ReTuneLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool down, int, int, int, int, ComboBox& box)
{
    const bool pressed = down || box.isPopupActive();
    const int off = pressed ? 2 : 0;
    const auto r = Rectangle<int> (off, off, w - 3, h - 3);

    if (! pressed)
    {
        g.setColour (thread);
        g.fillRect (r.translated (3, 3));
    }
    g.setColour (ink);
    g.fillRect (r);

    // pixel arrow
    const int cx = r.getRight() - 16, cy = r.getCentreY() - 2;
    g.setColour (paper);
    for (int row = 0; row < 4; ++row)
        g.fillRect (cx - 4 + row, cy + row, 9 - row * 2, 1);
    for (int row = 0; row < 4; ++row)
        g.fillRect (cx - 4 + row, cy + row + 1, 9 - row * 2, 1);

    if (box.isMouseOver (true) && ! pressed)
    {
        g.setColour (paper.withAlpha (0.6f));
        g.drawRect (r.reduced (2), 1);
    }
}

void ReTuneLookAndFeel::positionComboBoxText (ComboBox& box, Label& label)
{
    const int off = (box.isPopupActive() ? 2 : 0);
    label.setBounds (10 + off, off, box.getWidth() - 40, box.getHeight() - 3);
    label.setFont (getComboBoxFont (box));
}

Font ReTuneLookAndFeel::getComboBoxFont (ComboBox&)  { return crisp (1.5f); }
Font ReTuneLookAndFeel::getPopupMenuFont()           { return crisp (1.5f); }

void ReTuneLookAndFeel::drawPopupMenuBackground (Graphics& g, int w, int h)
{
    g.fillAll (paper);
    g.setColour (ink);
    g.drawRect (0, 0, w, h, 1);
}

void ReTuneLookAndFeel::drawPopupMenuItem (Graphics& g, const Rectangle<int>& area, bool isSeparator, bool isActive,
                                           bool isHighlighted, bool isTicked, bool, const String& itemText,
                                           const String&, const Drawable*, const Colour*)
{
    if (isSeparator)
    {
        g.setColour (rule);
        g.fillRect (area.reduced (8, 0).withHeight (1).withY (area.getCentreY()));
        return;
    }

    auto r = area.reduced (2, 0);
    if (isHighlighted && isActive)
    {
        g.setColour (ink);
        g.fillRect (r);
    }

    const Colour c = (isHighlighted && isActive) ? paper : (isActive ? ink : muted.withAlpha (0.5f));
    g.setColour (c);
    if (isTicked)
        g.fillRect (r.getX() + 9, r.getCentreY() - 3, 6, 6);

    g.setFont (crisp (1.5f, isTicked));
    g.drawText (itemText, r.withTrimmedLeft (24), Justification::centredLeft);
}

Font ReTuneLookAndFeel::getLabelFont (Label& l)
{
    if (dynamic_cast<Slider*> (l.getParentComponent()) != nullptr)
        return pixel (26.0f);
    return l.getFont();
}

Label* ReTuneLookAndFeel::createSliderTextBox (Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (pixel (26.0f));
    l->setColour (Label::textColourId, ink);
    l->setColour (Label::outlineColourId, Colours::transparentBlack);
    l->setColour (Label::backgroundColourId, Colours::transparentBlack);
    l->setColour (Label::outlineWhenEditingColourId, Colours::transparentBlack);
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
    auto r = getLocalBounds();

    g.setColour (L::wash);
    g.fillRect (r);
    g.setColour (L::rule);
    g.drawRect (r, 1);

    auto inner = r.toFloat().reduced (22.0f, 16.0f);

    // --- left: big dot-matrix note name
    auto noteArea = inner.removeFromLeft (170.0f);
    const int note = roundToInt (target);
    const bool on = alpha > 0.01f;
    g.setFont (L::pixel (74.0f));
    g.setColour (on ? L::ink.withAlpha (0.3f + 0.7f * alpha) : L::rule);
    g.drawText (on ? midiToName (note) : String ("--"),
                noteArea.removeFromTop (noteArea.getHeight() * 0.74f), Justification::centredLeft);

    g.setFont (L::crisp (1.5f));
    g.setColour (L::muted);
    String sub = "no input";
    if (on)
    {
        const int cents = roundToInt ((inMidi - target) * 100.0f);
        sub = "sung " + String (cents >= 0 ? "+" : "") + String (cents) + " ct";
    }
    g.drawText (sub, noteArea, Justification::topLeft);

    // --- right: dot-matrix tuner, -50..+50 cents around the target note, one dot per 2 cents
    inner.removeFromLeft (14.0f);
    auto meter = inner.withSizeKeepingCentre (inner.getWidth(), 70.0f);
    auto labels = meter.removeFromBottom (18.0f);
    const float midY = meter.getCentreY();
    const float pitch = 7.0f;   // vertical dot spacing
    auto xFor = [&] (float cents) { return meter.getX() + (cents + 50.0f) / 100.0f * meter.getWidth(); };

    const int outCol = roundToInt (shownOut / 2.0f);   // output snaps to the dot grid
    for (int col = -25; col <= 25; ++col)
    {
        const float x = xFor ((float) col * 2.0f);
        const int c = col * 2;
        const int tickDots = (c == 0) ? 5 : (c % 10 == 0 ? 3 : 1);
        const bool isOut = on && col == outCol;
        const int dots = isOut ? 7 : tickDots;

        for (int k = 0; k < dots; ++k)
        {
            const float y = midY + ((float) k - (float) (dots - 1) * 0.5f) * pitch;
            const float d = isOut ? 5.0f : 3.4f;
            g.setColour (isOut ? L::ink.withAlpha (alpha) : (c == 0 ? L::thread : L::rule));
            g.fillEllipse (x - d * 0.5f, y - d * 0.5f, d, d);
        }
    }

    g.setFont (L::pixel (21.0f));
    g.setColour (L::muted);
    g.drawText ("-50", labels.withWidth (44.0f).withX (xFor (-50) - 22.0f), Justification::centred);
    g.drawText ("0",   labels.withWidth (44.0f).withX (xFor (0) - 22.0f),   Justification::centred);
    g.drawText ("+50", labels.withWidth (44.0f).withX (xFor (50) - 22.0f),  Justification::centred);

    if (on)
    {
        // sung pitch: hollow square, moves smoothly
        const float xi = xFor (shownIn);
        g.setColour (L::muted.withAlpha (alpha));
        g.drawRect (xi - 7.0f, midY - 7.0f, 14.0f, 14.0f, 2.0f);
    }

    // legend
    auto legend = r.toFloat().reduced (22.0f, 12.0f).removeFromTop (18.0f).removeFromRight (204.0f);
    g.setFont (L::crisp (1.5f));
    g.setColour (L::muted);
    g.drawRect (legend.getX() + 1.0f, legend.getCentreY() - 5.0f, 10.0f, 10.0f, 1.5f);
    g.drawText ("your voice", legend.withTrimmedLeft (17.0f), Justification::centredLeft);
    for (int k = 0; k < 3; ++k)
    {
        g.setColour (L::ink);
        g.fillEllipse (legend.getX() + 116.0f, legend.getCentreY() - 7.0f + (float) k * 5.5f, 3.8f, 3.8f);
    }
    g.setColour (L::muted);
    g.drawText ("output", legend.withTrimmedLeft (126.0f), Justification::centredLeft);
}

//==============================================================================
Knob::Knob (AudioProcessorValueTreeState& state, const String& paramId, const String& title, double defaultValue)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::TextBoxBelow, false, 92, 22);
    slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    slider.setDoubleClickReturnValue (true, defaultValue);   // double-click resets
    slider.setPopupDisplayEnabled (false, false, nullptr);
    slider.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    slider.setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    slider.setColour (Slider::textBoxTextColourId, L::ink);
    addAndMakeVisible (slider);

    label.setText (title.toLowerCase(), dontSendNotification);
    label.setJustificationType (Justification::centred);
    label.setFont (L::crisp (1.5f));
    label.setColour (Label::textColourId, L::muted);
    addAndMakeVisible (label);

    attachment = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (state, paramId, slider);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (20));
    slider.setBounds (r);
}

//==============================================================================
namespace layout
{
    constexpr int border = 4;        // Win98 window edge
    constexpr int pad = 2;           // face colour between edge and contents
    constexpr int titleH = 28;
    constexpr int statusH = 24;
    constexpr int contentW = 660;
    constexpr int contentH = 418;
    constexpr int outer = border + pad;
    constexpr int width  = contentW + 4 + outer * 2;
    constexpr int height = outer + titleH + 4 + contentH + 4 + 4 + statusH + outer;
}

ReTuneEditor::ReTuneEditor (ReTuneProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      retune   (p.apvts, "retune",   "Retune Speed", 20.0),
      humanize (p.apvts, "humanize", "Humanize",     0.0),
      shift    (p.apvts, "shift",    "Shift",        0.0),
      fine     (p.apvts, "fine",     "Fine",         0.0),
      mix      (p.apvts, "mix",      "Mix",          100.0)
{
    setLookAndFeel (&lnf);
    logo = ImageCache::getFromMemory (BinaryData::spiral_png, BinaryData::spiral_pngSize);

    auto setupBox = [this] (ComboBox& box, Label& lab, const String& paramId, const String& title,
                            std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment>& att)
    {
        if (auto* param = dynamic_cast<AudioParameterChoice*> (proc.apvts.getParameter (paramId)))
            box.addItemList (param->choices, 1);
        box.setMouseCursor (MouseCursor::PointingHandCursor);
        addAndMakeVisible (box);
        att = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, paramId, box);

        lab.setText (title, dontSendNotification);
        lab.setFont (L::crisp (1.5f));
        lab.setColour (Label::textColourId, L::muted);
        lab.setJustificationType (Justification::centredLeft);
        lab.setBorderSize ({});
        addAndMakeVisible (lab);
    };

    setupBox (keyBox,   keyLabel,   "key",   "key",   keyAtt);
    setupBox (scaleBox, scaleLabel, "scale", "scale", scaleAtt);

    addAndMakeVisible (display);
    for (auto* k : { &retune, &humanize, &shift, &fine, &mix })
        addAndMakeVisible (k);

    retune.slider.setTooltip ("How fast notes snap to pitch. Instant = robotic hard-tune.");

    setSize (layout::width, layout::height);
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

    // status bar text only changes when the host changes sample rate
    if (std::abs (proc.getSampleRate() - lastRate) > 0.5)
    {
        lastRate = proc.getSampleRate();
        repaint (statusBar);
    }
}

void ReTuneEditor::paintFrame (Graphics& g)
{
    // window face and outer edge
    g.fillAll (L::face);
    raised (g, getLocalBounds());

    // title bar: the site blue running into its rule colour, like an active Win98 caption
    g.setGradientFill (ColourGradient (L::paper, (float) titleBar.getX(), 0.0f,
                                       L::rule.brighter (0.15f), (float) titleBar.getRight(), 0.0f, false));
    g.fillRect (titleBar);

    auto t = titleBar.reduced (4, 0);
    if (logo.isValid())
        g.drawImage (logo, t.removeFromLeft (22).withSizeKeepingCentre (22, 22).toFloat(), RectanglePlacement::centred);
    t.removeFromLeft (6);
    L::drawWordmark (g, t, L::crisp (1.5f, true), L::ink, L::ink.withAlpha (0.8f), false);

    // caption buttons (minimise, maximise, close)
    auto cap = titleBar.reduced (3, 4);
    const int bw = 20;
    auto closeB = cap.removeFromRight (bw);
    cap.removeFromRight (3);
    auto maxB = cap.removeFromRight (bw);
    auto minB = cap.removeFromRight (bw);

    for (auto b : { minB, maxB, closeB })
        button (g, b);

    g.setColour (L::darkShadow);
    // _
    g.fillRect (minB.getX() + 5, minB.getBottom() - 6, 8, 2);
    // □
    g.drawRect (maxB.getX() + 5, maxB.getY() + 4, 10, 9, 1);
    g.fillRect (maxB.getX() + 5, maxB.getY() + 4, 10, 2);
    // × as pixel steps
    {
        const int cx = closeB.getX() + 5, cy = closeB.getY() + 5;
        for (int i = 0; i < 8; ++i)
        {
            g.fillRect (cx + i, cy + i, 2, 1);
            g.fillRect (cx + 7 - i, cy + i, 2, 1);
        }
    }

    // client area sunk into the window
    sunken (g, client.expanded (2));
}

void ReTuneEditor::paintStatusBar (Graphics& g)
{
    auto s = statusBar;
    const double rate = proc.getSampleRate();
    const double latencyMs = rate > 0 ? 1000.0 * proc.getLatencySamples() / rate : 0.0;

    const String fields[] = {
        "latency " + (rate > 0 ? String (latencyMs, 1) + " ms" : String ("--")),
        rate > 0 ? String (rate / 1000.0, 1) + " kHz" : String ("-- kHz"),
        "klinkam.xyz"
    };
    const int widths[] = { 170, 110, 0 };

    g.setFont (L::crisp (1.5f));
    for (int i = 0; i < 3; ++i)
    {
        auto f = (widths[i] > 0) ? s.removeFromLeft (widths[i]) : s.withTrimmedRight (18);
        s.removeFromLeft (3);
        field (g, f);
        g.setColour (L::darkShadow);
        g.drawText (fields[i], f.reduced (7, 0), i == 2 ? Justification::centredRight : Justification::centredLeft);
    }

    // size grip
    const int gx = statusBar.getRight(), gy = statusBar.getBottom();
    for (int i = 0; i < 3; ++i)
    {
        const int o = 4 + i * 4;
        g.setColour (L::hilite);
        g.drawLine ((float) (gx - o), (float) gy - 1.0f, (float) gx - 1.0f, (float) (gy - o), 1.0f);
        g.setColour (L::shadow);
        g.drawLine ((float) (gx - o + 1), (float) gy - 1.0f, (float) gx - 1.0f, (float) (gy - o + 1), 1.0f);
    }
}

void ReTuneEditor::paint (Graphics& g)
{
    paintFrame (g);
    paintStatusBar (g);

    // site page inside the window
    g.setColour (L::paper);
    g.fillRect (client);

    // header: spiral + dot-matrix wordmark, like the site's header mark
    if (logo.isValid())
        g.drawImage (logo, logoArea.toFloat(), RectanglePlacement::centred);

    L::drawWordmark (g, wordmarkArea, L::pixel (46.0f), L::ink, L::thread, true);

    // rules between knob groups
    const auto kb = retune.getBounds().getUnion (mix.getBounds());
    g.setColour (L::rule);
    for (auto* k : { &humanize, &fine })
        g.fillRect (k->getRight() + 6, kb.getY() + 24, 1, kb.getHeight() - 54);
}

void ReTuneEditor::resized()
{
    using namespace layout;
    auto r = getLocalBounds().reduced (outer);

    titleBar = r.removeFromTop (titleH);
    r.removeFromTop (4 + 2);
    statusBar = r.removeFromBottom (statusH);
    r.removeFromBottom (4 + 2);
    client = r.withTrimmedLeft (2).withTrimmedRight (2);

    auto c = client.reduced (24, 0);

    // header
    auto header = c.removeFromTop (88);
    auto scaleCol = header.removeFromRight (196);
    header.removeFromRight (14);
    auto keyCol = header.removeFromRight (90);

    for (auto [col, box, lab] : { std::tuple { keyCol, &keyBox, &keyLabel },
                                  std::tuple { scaleCol, &scaleBox, &scaleLabel } })
    {
        col.removeFromTop (18);
        lab->setBounds (col.removeFromTop (20));
        box->setBounds (col.removeFromTop (37));
    }

    auto mark = header.withTrimmedTop (16).withHeight (60);
    logoArea = mark.removeFromLeft (64).withSizeKeepingCentre (64, 64);
    mark.removeFromLeft (12);
    wordmarkArea = mark.withTrimmedTop (4);

    // pitch display
    display.setBounds (c.removeFromTop (150));
    c.removeFromTop (18);

    // knobs
    auto knobs = c.removeFromTop (150);
    const int w = knobs.getWidth() / 5;
    for (auto* k : { &retune, &humanize, &shift, &fine, &mix })
        k->setBounds (knobs.removeFromLeft (w).reduced (6, 0));
}
