#include "PsyBassEditor.h"
#include "PsyBassModels.h"

using namespace juce;

namespace psyui
{
static Font uiFont (float h, bool bold = false)
{
    return Font (FontOptions (h, bold ? Font::bold : Font::plain));
}

//==============================================================================
Look::Look()
{
    setColour (ComboBox::backgroundColourId, col::body);
    setColour (ComboBox::outlineColourId, col::panelEdge);
    setColour (ComboBox::textColourId, col::text);
    setColour (ComboBox::arrowColourId, col::cyan);
    setColour (PopupMenu::backgroundColourId, col::panel);
    setColour (PopupMenu::textColourId, col::text);
    setColour (PopupMenu::highlightedBackgroundColourId, col::magenta.withAlpha (0.6f));
    setColour (PopupMenu::highlightedTextColourId, Colours::white);
    setColour (Label::textColourId, col::text);
    setColour (Slider::textBoxTextColourId, col::dim);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (TextButton::textColourOffId, col::dim);
    setColour (TextButton::textColourOnId, col::bg);
    setColour (TextEditor::backgroundColourId, col::body);
    setColour (TextEditor::textColourId, col::text);
    setColour (TextEditor::highlightColourId, col::magenta.withAlpha (0.4f));
    setColour (CaretComponent::caretColourId, col::cyan);
}

void Look::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                             float startAngle, float endAngle, Slider& s)
{
    auto bounds = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
    const float size   = jmin (bounds.getWidth(), bounds.getHeight());
    auto r             = Rectangle<float> (size, size).withCentre (bounds.getCentre());
    const float radius = size * 0.5f;
    const auto c       = r.getCentre();
    const float lineW  = jmax (2.5f, radius * 0.15f);
    const float arcR   = radius - lineW * 0.5f;

    Path bgArc;
    bgArc.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (col::track);
    g.strokePath (bgArc, PathStrokeType (lineW, PathStrokeType::curved, PathStrokeType::rounded));

    const float angle = startAngle + pos * (endAngle - startAngle);
    float from = startAngle;
    if (s.getMinimum() < 0.0 && s.getMaximum() > 0.0)
        from = startAngle + (float) s.valueToProportionOfLength (0.0) * (endAngle - startAngle);

    if (std::abs (angle - from) > 0.001f)
    {
        Path valArc;
        valArc.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, jmin (from, angle), jmax (from, angle), true);
        g.setGradientFill (ColourGradient (col::cyan, r.getX(), r.getBottom(), col::magenta, r.getRight(), r.getY(), false));
        g.strokePath (valArc, PathStrokeType (lineW, PathStrokeType::curved, PathStrokeType::rounded));
    }

    const float bodyR = arcR - lineW * 1.1f;
    g.setGradientFill (ColourGradient (col::body.brighter (0.25f), c.x, c.y - bodyR, col::body.darker (0.4f), c.x, c.y + bodyR, false));
    g.fillEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);
    g.setColour (col::panelEdge);
    g.drawEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.0f);

    Path ptr;
    ptr.addRoundedRectangle (-1.5f, -bodyR + 2.0f, 3.0f, bodyR * 0.55f, 1.5f);
    ptr.applyTransform (AffineTransform::rotation (angle).translated (c.x, c.y));
    g.setColour (col::text);
    g.fillPath (ptr);
}

void Look::drawToggleButton (Graphics& g, ToggleButton& b, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (2.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? col::cyan : col::body);
    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (highlighted ? col::magenta : col::panelEdge);
    g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.2f);
    g.setColour (on ? col::bg : col::dim);
    g.setFont (uiFont (12.0f, true));
    g.drawText (b.getButtonText(), r, Justification::centred);
}

void Look::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.5f);
    const bool on = b.getToggleState();
    if (on)
        g.setGradientFill (ColourGradient (col::cyan, r.getX(), r.getY(), col::magenta, r.getRight(), r.getBottom(), false));
    else
        g.setColour (highlighted ? col::body.brighter (0.2f) : col::body);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (col::panelEdge);
    g.drawRoundedRectangle (r, 5.0f, 1.0f);
}

Font Look::getComboBoxFont (ComboBox&) { return uiFont (12.0f, true); }
Font Look::getPopupMenuFont()          { return uiFont (14.0f); }

//==============================================================================
static void styleLabel (Label& l, const String& text)
{
    l.setText (text, dontSendNotification);
    l.setJustificationType (Justification::centred);
    l.setFont (uiFont (12.0f, true));
    l.setColour (Label::textColourId, col::text);
    l.setInterceptsMouseClicks (false, false);
}

Knob::Knob (APVTS& s, const String& id, const String& name)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::TextBoxBelow, false, 80, 15);
    slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    slider.setColour (Slider::textBoxTextColourId, col::dim);
    slider.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    slider.setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    slider.setColour (Slider::textBoxHighlightColourId, col::magenta.withAlpha (0.4f));
    addAndMakeVisible (slider);
    styleLabel (label, name);
    addAndMakeVisible (label);
    att = std::make_unique<APVTS::SliderAttachment> (s, id, slider);
    if (auto* p = s.getParameter (id))
        slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
}

void Knob::resized()
{
    auto b = getLocalBounds();
    label.setBounds (b.removeFromTop (15));
    slider.setTextBoxStyle (Slider::TextBoxBelow, false, jmax (40, b.getWidth()), 15);
    slider.setBounds (b);
}

ChoiceCell::ChoiceCell (APVTS& s, const String& id, const String& name)
{
    if (auto* c = dynamic_cast<AudioParameterChoice*> (s.getParameter (id)))
        box.addItemList (c->choices, 1);
    box.setJustificationType (Justification::centred);
    addAndMakeVisible (box);
    styleLabel (label, name);
    addAndMakeVisible (label);
    att = std::make_unique<APVTS::ComboBoxAttachment> (s, id, box);
}

void ChoiceCell::resized()
{
    auto b = getLocalBounds();
    label.setBounds (b.removeFromTop (15));
    box.setBounds (b.withSizeKeepingCentre (jmin (b.getWidth(), 110), 24));
}

ToggleCell::ToggleCell (APVTS& s, const String& id, const String& name, const String& buttonText)
{
    button.setButtonText (buttonText);
    addAndMakeVisible (button);
    styleLabel (label, name);
    addAndMakeVisible (label);
    att = std::make_unique<APVTS::ButtonAttachment> (s, id, button);
}

void ToggleCell::resized()
{
    auto b = getLocalBounds();
    label.setBounds (b.removeFromTop (15));
    button.setBounds (b.withSizeKeepingCentre (jmin (b.getWidth() - 4, 58), 24));
}

//==============================================================================
int Page::addSection (const String& title, float weight)
{
    Section s;
    s.title  = title;
    s.weight = weight;
    sections.push_back (s);
    return (int) sections.size() - 1;
}

void Page::paint (Graphics& g)
{
    for (auto& s : sections)
    {
        if (s.area.isEmpty()) continue;
        auto r = s.area.toFloat();
        g.setColour (col::panel);
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (col::panelEdge);
        g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);
        auto t = s.area.reduced (10, 4).removeFromTop (16);
        g.setGradientFill (ColourGradient (col::cyan, (float) t.getX(), 0.0f, col::magenta, (float) t.getX() + 140.0f, 0.0f, false));
        g.setFont (uiFont (12.5f, true));
        g.drawText (s.title, t, Justification::centredLeft);
    }
}

void Page::resized()
{
    auto area = getLocalBounds().reduced (8, 4);
    const int gap = 8;
    const int nRows = (int) rows.size();
    if (nRows == 0) return;
    const int rowH = (area.getHeight() - gap * (nRows - 1)) / nRows;

    for (auto& row : rows)
    {
        auto rowArea = area.removeFromTop (rowH);
        area.removeFromTop (gap);
        float total = 0.0f;
        for (int si : row)
        {
            auto& s = sections[(size_t) si];
            total += s.weight > 0.0f ? s.weight : (float) jmax (1, (int) s.items.size());
        }
        const int avail = rowArea.getWidth() - gap * ((int) row.size() - 1);
        for (size_t k = 0; k < row.size(); ++k)
        {
            auto& s = sections[(size_t) row[k]];
            const float wgt = s.weight > 0.0f ? s.weight : (float) jmax (1, (int) s.items.size());
            const int w = k + 1 == row.size() ? rowArea.getWidth() : roundToInt ((float) avail * wgt / total);
            s.area = rowArea.removeFromLeft (w);
            rowArea.removeFromLeft (gap);

            auto inner = s.area.reduced (6, 4);
            inner.removeFromTop (18);
            if (s.custom != nullptr)
            {
                s.custom->setBounds (inner.reduced (4, 0));
            }
            else if (! s.items.empty())
            {
                const int cellW = inner.getWidth() / (int) s.items.size();
                for (size_t i = 0; i < s.items.size(); ++i)
                {
                    auto cell = i + 1 == s.items.size() ? inner : inner.removeFromLeft (cellW);
                    s.items[i]->setBounds (cell.reduced (2, 0));
                }
            }
        }
    }
}

//==============================================================================
Scope::Scope (PsyBassProcessor& p) : proc (p)
{
    autoBtn.setToggleState (true, dontSendNotification);
    autoBtn.setTooltip ("Aggancia la finestra a 2 cicli della nota suonata");
    addAndMakeVisible (autoBtn);
    zoom.setSliderStyle (Slider::LinearHorizontal);
    zoom.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    zoom.setRange (128.0, 8192.0, 1.0);
    zoom.setSkewFactorFromMidPoint (1024.0);
    zoom.setValue (2048.0, dontSendNotification);
    zoom.setColour (Slider::trackColourId, col::magenta);
    zoom.setColour (Slider::backgroundColourId, col::track);
    zoom.setColour (Slider::thumbColourId, col::cyan);
    addAndMakeVisible (zoom);
    startTimerHz (30);
}

void Scope::resized()
{
    auto b = getLocalBounds().reduced (8, 6).removeFromTop (22);
    autoBtn.setBounds (b.removeFromRight (62));
    b.removeFromRight (6);
    zoom.setBounds (b.removeFromRight (130));
}

void Scope::timerCallback()
{
    constexpr int size = PsyBassProcessor::kScopeSize;
    constexpr int mask = size - 1;
    const int w = proc.scopeWrite.load (std::memory_order_acquire);
    const double sr = proc.currentSampleRate.load();
    shownFreq = proc.scopeFreq.load();
    zoom.setEnabled (! autoBtn.getToggleState());

    int len = (int) zoom.getValue();
    if (autoBtn.getToggleState() && shownFreq > 1.0f)
        len = jlimit (64, 8192, roundToInt (2.0 * sr / (double) shownFreq));

    const int maxSearch = jmin (len + 16, size - len - 4);
    int start = w - len;
    for (int k = 0; k < maxSearch; ++k)
    {
        const int i = w - len - k;
        const float a = proc.scopeBuffer[(i - 1 + 2 * size) & mask];
        const float b = proc.scopeBuffer[(i + 2 * size) & mask];
        if (a <= 0.0f && b > 0.0f) { start = i; break; }
    }
    data.resize ((size_t) len);
    float peak = 0.0f;
    for (int j = 0; j < len; ++j)
    {
        data[(size_t) j] = proc.scopeBuffer[(start + j + 2 * size) & mask];
        peak = jmax (peak, std::abs (data[(size_t) j]));
    }
    // auto-gain: la forma d'onda riempie sempre il display, anche quando il suono decade
    const float target = peak > 1.0e-4f ? jlimit (0.25f, 40.0f, 0.85f / peak) : displayGain;
    displayGain += (target - displayGain) * 0.35f;
    repaint();
}

void Scope::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (Colour (0xff07060d));
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (col::panelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);

    auto plot = r.reduced (10.0f, 8.0f);
    g.setColour (col::track.withAlpha (0.6f));
    for (int i = 1; i < 8; ++i)
    {
        const float x = plot.getX() + plot.getWidth() * (float) i / 8.0f;
        g.drawVerticalLine (roundToInt (x), plot.getY(), plot.getBottom());
    }
    for (int i = 1; i < 4; ++i)
    {
        const float y = plot.getY() + plot.getHeight() * (float) i / 4.0f;
        g.drawHorizontalLine (roundToInt (y), plot.getX(), plot.getRight());
    }
    g.setColour (col::dim.withAlpha (0.5f));
    g.drawHorizontalLine (roundToInt (plot.getCentreY()), plot.getX(), plot.getRight());

    if (data.size() > 1)
    {
        Path path;
        const float n = (float) (data.size() - 1);
        const float half = plot.getHeight() * 0.5f / 1.1f;
        for (size_t i = 0; i < data.size(); ++i)
        {
            const float x = plot.getX() + plot.getWidth() * (float) i / n;
            const float y = plot.getCentreY() - jlimit (-1.2f, 1.2f, data[i] * displayGain) * half;
            if (i == 0) path.startNewSubPath (x, y); else path.lineTo (x, y);
        }
        g.setColour (col::magenta.withAlpha (0.18f));
        g.strokePath (path, PathStrokeType (6.0f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (col::cyan.withAlpha (0.35f));
        g.strokePath (path, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (col::cyan.brighter (0.4f));
        g.strokePath (path, PathStrokeType (1.4f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    g.setFont (uiFont (12.0f, true));
    g.setColour (col::dim);
    String info = "OSCILLOSCOPE";
    if (shownFreq > 1.0f)
    {
        const int note = roundToInt (69.0f + 12.0f * std::log2 (shownFreq / 440.0f));
        info << "   " << String (shownFreq, 1) << " Hz   " << MidiMessage::getMidiNoteName (note, true, true, 3);
    }
    info << "   gain x" << String (displayGain, 1);
    g.drawText (info, getLocalBounds().reduced (14, 8).removeFromTop (20), Justification::centredLeft);
}
} // namespace psyui

//==============================================================================
PsyBassEditor::PsyBassEditor (PsyBassProcessor& p)
    : AudioProcessorEditor (&p), proc (p), scope (p)
{
    setLookAndFeel (&look);
    auto& st = proc.apvts;
    using namespace psyui;

    // ---- pagina MODEL (stile VB-1: pochi controlli grandi)
    {
        auto& P = modelPage;
        const int sStr  = P.addSection ("STRING  (VB-1)");
        P.add<Knob> (sStr, st, "vbWave", "Wave");
        P.add<Knob> (sStr, st, "vbPick", "Pick Pos");
        P.add<Knob> (sStr, st, "vbPickup", "Pickup Pos");
        P.add<Knob> (sStr, st, "vbDamper", "Damper");
        const int sLay  = P.addSection ("LAYERS");
        P.add<Knob> (sLay, st, "vbLevel", "VB String");
        P.add<Knob> (sLay, st, "oscALevel", "Osc A");
        P.add<Knob> (sLay, st, "oscBLevel", "Osc B");
        P.add<Knob> (sLay, st, "subLevel", "Sub");
        P.add<Knob> (sLay, st, "noise", "Noise");
        const int sTone = P.addSection ("TONE");
        P.add<Knob> (sTone, st, "cutoff", "Cutoff");
        P.add<Knob> (sTone, st, "reso", "Reso");
        P.add<Knob> (sTone, st, "fEnv", "Env Amt");
        P.add<Knob> (sTone, st, "fltD", "Env Decay");
        const int sPun  = P.addSection ("PUNCH");
        P.add<Knob> (sPun, st, "ampD", "Amp Decay");
        P.add<Knob> (sPun, st, "pitchAmt", "Pitch Env");
        P.add<Knob> (sPun, st, "pitchDec", "Pitch Dec");
        const int sDrv  = P.addSection ("DRIVE");
        P.add<ChoiceCell> (sDrv, st, "drvType", "Type");
        P.add<Knob> (sDrv, st, "drvAmt", "Amount");
        const int sOut  = P.addSection ("OUTPUT");
        P.add<Knob> (sOut, st, "glide", "Glide");
        P.add<Knob> (sOut, st, "volume", "Volume");
        const int sSub  = P.addSection ("SUB OSC");
        P.add<ChoiceCell> (sSub, st, "subWave", "Wave");
        P.add<Knob> (sSub, st, "subOct", "Octave");
        P.add<ToggleCell> (sSub, st, "subThru", "Thru Filter");
        const int sInfo = P.addSection ("MODEL", 9.0f);
        infoLabel.setJustificationType (Justification::topLeft);
        infoLabel.setFont (psyui::uiFont (15.0f));
        infoLabel.setColour (Label::textColourId, col::text);
        infoLabel.setMinimumHorizontalScale (1.0f);
        P.setCustom (sInfo, &infoLabel);
        P.setRows ({ { sStr, sLay }, { sTone, sPun, sDrv, sOut }, { sSub, sInfo } });
    }

    // ---- pagina SYNTH (sintesi completa)
    {
        auto& P = synthPage;
        auto addOsc = [&] (const char* title, const String& pre)
        {
            const int s = P.addSection (title);
            P.add<ChoiceCell> (s, st, pre + "Wave", "Wave");
            P.add<Knob> (s, st, pre + "Oct", "Octave");
            P.add<Knob> (s, st, pre + "Semi", "Semi");
            P.add<Knob> (s, st, pre + "Fine", "Fine");
            P.add<Knob> (s, st, pre + "Pw", "PW");
            P.add<Knob> (s, st, pre + "Voices", "Voices");
            P.add<Knob> (s, st, pre + "Detune", "Detune");
            P.add<Knob> (s, st, pre + "Level", "Level");
            return s;
        };
        const int sA = addOsc ("OSC A", "oscA");
        const int sB = addOsc ("OSC B", "oscB");

        const int sVb = P.addSection ("VB STRING");
        P.add<Knob> (sVb, st, "vbOct", "Octave");
        P.add<Knob> (sVb, st, "vbWave", "Wave");
        P.add<Knob> (sVb, st, "vbPick", "Pick");
        P.add<Knob> (sVb, st, "vbPickup", "Pickup");
        P.add<Knob> (sVb, st, "vbDamper", "Damper");
        P.add<Knob> (sVb, st, "vbLevel", "Level");
        const int sSub = P.addSection ("SUB OSC");
        P.add<ChoiceCell> (sSub, st, "subWave", "Wave");
        P.add<Knob> (sSub, st, "subOct", "Octave");
        P.add<Knob> (sSub, st, "subLevel", "Level");
        P.add<ToggleCell> (sSub, st, "subThru", "Thru Flt");
        const int sNz = P.addSection ("NOISE");
        P.add<Knob> (sNz, st, "noise", "Level");
        const int sPt = P.addSection ("PITCH ENV");
        P.add<Knob> (sPt, st, "pitchAmt", "Amount");
        P.add<Knob> (sPt, st, "pitchDec", "Decay");

        const int sF = P.addSection ("FILTER");
        P.add<ChoiceCell> (sF, st, "fType", "Type");
        P.add<Knob> (sF, st, "cutoff", "Cutoff");
        P.add<Knob> (sF, st, "reso", "Reso");
        P.add<Knob> (sF, st, "fDrive", "Drive");
        P.add<Knob> (sF, st, "fEnv", "Env");
        P.add<Knob> (sF, st, "fKey", "Key Trk");
        P.add<Knob> (sF, st, "fVel", "Vel");
        const int sFe = P.addSection ("FILTER ENV");
        P.add<Knob> (sFe, st, "fltA", "Attack");
        P.add<Knob> (sFe, st, "fltD", "Decay");
        P.add<Knob> (sFe, st, "fltS", "Sustain");
        P.add<Knob> (sFe, st, "fltR", "Release");
        const int sAe = P.addSection ("AMP ENV");
        P.add<Knob> (sAe, st, "ampA", "Attack");
        P.add<Knob> (sAe, st, "ampD", "Decay");
        P.add<Knob> (sAe, st, "ampS", "Sustain");
        P.add<Knob> (sAe, st, "ampR", "Release");

        const int sL = P.addSection ("LFO");
        P.add<ChoiceCell> (sL, st, "lfoWave", "Wave");
        P.add<Knob> (sL, st, "lfoRate", "Rate");
        P.add<ToggleCell> (sL, st, "lfoSync", "Sync");
        P.add<ChoiceCell> (sL, st, "lfoDiv", "Division");
        P.add<Knob> (sL, st, "lfoCut", "> Cutoff");
        P.add<Knob> (sL, st, "lfoPitch", "> Pitch");
        P.add<ToggleCell> (sL, st, "lfoRetrig", "Retrig");
        const int sD = P.addSection ("DRIVE");
        P.add<ChoiceCell> (sD, st, "drvType", "Type");
        P.add<Knob> (sD, st, "drvAmt", "Amount");
        P.add<Knob> (sD, st, "drvMix", "Mix");
        const int sG = P.addSection ("GLOBAL");
        P.add<Knob> (sG, st, "glide", "Glide");
        P.add<ToggleCell> (sG, st, "legato", "Legato");
        P.add<ToggleCell> (sG, st, "retrig", "Ph Retrig");
        P.add<Knob> (sG, st, "velSens", "Vel Sens");
        P.add<Knob> (sG, st, "width", "Width");
        P.add<Knob> (sG, st, "volume", "Volume");

        P.setRows ({ { sA, sB }, { sVb, sSub, sNz, sPt }, { sF, sFe, sAe }, { sL, sD, sG } });
    }

    addAndMakeVisible (scope);
    addChildComponent (modelPage);
    addChildComponent (synthPage);

    for (auto* b : { &tabModel, &tabSynth })
    {
        b->setClickingTogglesState (true);
        b->setRadioGroupId (1001);
        addAndMakeVisible (b);
    }
    tabModel.onClick = [this] { if (tabModel.getToggleState()) showPage (0); };
    tabSynth.onClick = [this] { if (tabSynth.getToggleState()) showPage (1); };

    const auto& models = psy::getModels();
    for (size_t i = 0; i < models.size(); ++i)
        modelBox.addItem (String::fromUTF8 (models[i].name), (int) i + 1);
    modelBox.setJustificationType (Justification::centred);
    modelBox.onChange = [this] { if (modelBox.getSelectedId() > 0) selectModel (modelBox.getSelectedId() - 1); };
    addAndMakeVisible (modelBox);

    prevBtn.onClick = [this] { const int n = (int) psy::getModels().size(); selectModel ((proc.getCurrentModel() + n - 1) % n); };
    nextBtn.onClick = [this] { const int n = (int) psy::getModels().size(); selectModel ((proc.getCurrentModel() + 1) % n); };
    addAndMakeVisible (prevBtn);
    addAndMakeVisible (nextBtn);

    tabModel.setToggleState (true, dontSendNotification);
    showPage (0);
    refreshInfo();
    startTimerHz (5);
    setSize (1180, 760);
}

PsyBassEditor::~PsyBassEditor()
{
    setLookAndFeel (nullptr);
}

void PsyBassEditor::showPage (int index)
{
    modelPage.setVisible (index == 0);
    synthPage.setVisible (index == 1);
}

void PsyBassEditor::selectModel (int index)
{
    proc.loadModel (index);
    refreshInfo();
}

void PsyBassEditor::refreshInfo()
{
    const auto& models = psy::getModels();
    const int m = jlimit (0, (int) models.size() - 1, proc.getCurrentModel());
    shownModel = m;
    modelBox.setSelectedId (m + 1, dontSendNotification);
    infoLabel.setText (String::fromUTF8 (models[(size_t) m].name) + "\n\n" + String::fromUTF8 (models[(size_t) m].desc),
                       dontSendNotification);
}

void PsyBassEditor::timerCallback()
{
    if (proc.getCurrentModel() != shownModel)
        refreshInfo();
}

void PsyBassEditor::paint (Graphics& g)
{
    g.fillAll (psyui::col::bg);
    auto header = getLocalBounds().removeFromTop (56).reduced (16, 0);
    g.setGradientFill (ColourGradient (psyui::col::cyan, (float) header.getX(), 0.0f,
                                       psyui::col::magenta, (float) header.getX() + 200.0f, 0.0f, false));
    g.setFont (psyui::uiFont (30.0f, true));
    g.drawText ("PSYBASS", header.removeFromLeft (180), Justification::centredLeft);
    g.setColour (psyui::col::dim);
    g.setFont (psyui::uiFont (12.0f));
    g.drawText ("psytrance bass machine  v0.1", header.removeFromLeft (200), Justification::centredLeft);
}

void PsyBassEditor::resized()
{
    auto b = getLocalBounds();
    auto header = b.removeFromTop (56).reduced (16, 12);
    header.removeFromLeft (380);
    tabSynth.setBounds (header.removeFromRight (90));
    header.removeFromRight (6);
    tabModel.setBounds (header.removeFromRight (90));
    header.removeFromRight (30);
    nextBtn.setBounds (header.removeFromRight (32));
    header.removeFromRight (4);
    modelBox.setBounds (header.removeFromRight (220));
    header.removeFromRight (4);
    prevBtn.setBounds (header.removeFromRight (32));

    scope.setBounds (b.removeFromTop (150).reduced (16, 4));
    b.removeFromTop (4);
    auto pageArea = b.reduced (8, 4);
    modelPage.setBounds (pageArea);
    synthPage.setBounds (pageArea);
}
