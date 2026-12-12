#include "PluginEditor.h"

using namespace juce;

//==============================================================================
ui::LookAndFeel::LookAndFeel()
{
    setColour (Slider::textBoxTextColourId, text);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Label::textColourId, text);
    setColour (ComboBox::backgroundColourId, Colour (0xff0f0f1c));
    setColour (ComboBox::outlineColourId, edge);
    setColour (ComboBox::textColourId, accent);
    setColour (ComboBox::arrowColourId, accent);
    setColour (PopupMenu::backgroundColourId, Colour (0xff12121f));
    setColour (PopupMenu::textColourId, text);
    setColour (PopupMenu::highlightedBackgroundColourId, accent.withAlpha (0.25f));
    setColour (PopupMenu::highlightedTextColourId, accent);
    setColour (ToggleButton::textColourId, text);
}

void ui::LookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                        float a0, float a1, Slider& s)
{
    auto r = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
    const float rad = jmin (r.getWidth(), r.getHeight()) * 0.5f;
    const auto c = r.getCentre();
    const float ang = a0 + pos * (a1 - a0);
    const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
    const float from = bipolar ? (a0 + a1) * 0.5f : a0;

    Path track;
    track.addCentredArc (c.x, c.y, rad - 3, rad - 3, 0, a0, a1, true);
    g.setColour (dim);
    g.strokePath (track, PathStrokeType (3.5f, PathStrokeType::curved, PathStrokeType::rounded));

    Path val;
    val.addCentredArc (c.x, c.y, rad - 3, rad - 3, 0, jmin (from, ang), jmax (from, ang), true);
    g.setColour (accent.withAlpha (0.25f));
    g.strokePath (val, PathStrokeType (8.0f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour (accent);
    g.strokePath (val, PathStrokeType (3.5f, PathStrokeType::curved, PathStrokeType::rounded));

    const float br = rad - 9;
    g.setGradientFill (ColourGradient (Colour (0xff2c2c48), c.x, c.y - br, Colour (0xff12121f), c.x, c.y + br, false));
    g.fillEllipse (c.x - br, c.y - br, br * 2, br * 2);
    g.setColour (edge);
    g.drawEllipse (c.x - br, c.y - br, br * 2, br * 2, 1.0f);

    Path ptr;
    ptr.addRoundedRectangle (-1.5f, -br + 3, 3.0f, br * 0.55f, 1.5f);
    g.setColour (Colours::white.withAlpha (0.9f));
    g.fillPath (ptr, AffineTransform::rotation (ang).translated (c.x, c.y));
}

void ui::LookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? accent2.withAlpha (0.22f) : Colour (0xff0f0f1c));
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (on ? accent2 : (over ? text : edge));
    g.drawRoundedRectangle (r, 5.0f, 1.3f);
    g.setColour (on ? accent2 : text);
    g.setFont (FontOptions (12.5f).withStyle ("Bold"));
    g.drawText (b.getButtonText(), r, Justification::centred);
}

//==============================================================================
ui::Knob::Knob (AudioProcessorValueTreeState& s, const String& id, const String& name)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    slider.setColour (Slider::textBoxTextColourId, text);
    slider.setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    slider.setTextBoxStyle (Slider::TextBoxBelow, false, 70, 15);
    slider.setRotaryParameters (MathConstants<float>::pi * 1.2f, MathConstants<float>::pi * 2.8f, true);
    addAndMakeVisible (slider);
    label.setText (name, dontSendNotification);
    label.setJustificationType (Justification::centred);
    label.setFont (FontOptions (11.5f).withStyle ("Bold"));
    label.setColour (Label::textColourId, text.withAlpha (0.75f));
    addAndMakeVisible (label);
    att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (s, id, slider);
}

void ui::Knob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (14));
    slider.setBounds (r);
}

//==============================================================================
void ui::WaveDisplay::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (Colour (0xff07070e));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (edge);
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);

    g.setColour (dim.withAlpha (0.5f));
    g.drawHorizontalLine ((int) r.getCentreY(), r.getX() + 4, r.getRight() - 4);

    const float shape = state.getRawParameterValue ("shape")->load();
    const float warp  = state.getRawParameterValue ("warp")->load();
    const float sub   = state.getRawParameterValue ("sub")->load();
    const float lvl   = state.getRawParameterValue ("oscLevel")->load();

    auto plot = [&] (auto fn, Colour col, float thick)
    {
        Path p;
        const int N = (int) r.getWidth() - 12;
        for (int i = 0; i <= N; ++i)
        {
            const float t = (float) i / (float) N * 2.0f;   // two cycles
            const float v = fn (t);
            const float px = r.getX() + 6 + (float) i;
            const float py = r.getCentreY() - v * r.getHeight() * 0.38f;
            if (i == 0) p.startNewSubPath (px, py); else p.lineTo (px, py);
        }
        g.setColour (col.withAlpha (0.25f));
        g.strokePath (p, PathStrokeType (thick + 4.0f));
        g.setColour (col);
        g.strokePath (p, PathStrokeType (thick));
    };

    plot ([&] (float t) { return std::sin (psy::kTwoPi * t * 0.5f) * sub; }, ui::accent2.withAlpha (0.7f), 1.2f);
    plot ([&] (float t) { return psy::morphWave (t - std::floor (t), shape, warp) * jmax (0.15f, lvl); }, ui::accent, 2.0f);

    g.setColour (text.withAlpha (0.5f));
    g.setFont (FontOptions (10.5f));
    const char* names[] = { "SINE", "TRI", "SAW", "SQR" };
    g.drawText (String (names[jlimit (0, 3, roundToInt (shape * 3))]) + "  /  warp " + String (roundToInt (warp * 100)) + "%",
                r.reduced (8, 4), Justification::bottomLeft);
}

//==============================================================================
void ui::StepDisplay::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const int idx = jlimit (0, psy::kNumPatterns - 1, (int) state.getRawParameterValue ("pattern")->load());
    const bool rollOn = state.getRawParameterValue ("rollOn")->load() > 0.5f;
    const auto& pat = psy::kPatterns[idx];
    const int cur = step.load();

    const float gap = 4.0f;
    const float w = (r.getWidth() - gap * (pat.length - 1)) / (float) pat.length;
    for (int i = 0; i < pat.length; ++i)
    {
        Rectangle<float> cell (r.getX() + i * (w + gap), r.getY(), w, r.getHeight());
        const char c = pat.steps[i];
        const bool beat = (i % pat.stepsPerBeat) == 0;
        const bool active = rollOn && i == cur;

        Colour fill = c == '-' ? Colour (0xff0f0f1c) : (c == 'o' ? accent2.withAlpha (0.35f) : accent.withAlpha (0.28f));
        if (active) fill = c == '-' ? Colour (0xff2a2a40) : (c == 'o' ? accent2 : accent);
        if (! rollOn) fill = fill.withMultipliedSaturation (0.2f);
        g.setColour (fill);
        g.fillRoundedRectangle (cell, 4.0f);
        g.setColour (beat ? text.withAlpha (0.55f) : edge);
        g.drawRoundedRectangle (cell.reduced (0.5f), 4.0f, beat ? 1.4f : 1.0f);

        g.setFont (FontOptions (10.0f).withStyle ("Bold"));
        g.setColour (active ? Colours::black : text.withAlpha (0.6f));
        g.drawText (c == '-' ? (beat ? "K" : "") : (c == 'o' ? "8va" : ""), cell, Justification::centred);
    }
}

//==============================================================================
PsyRollerEditor::PsyRollerEditor (PsyRollerProcessor& p)
    : AudioProcessorEditor (&p), proc (p), wave (p.apvts), steps (p.apvts, p.uiStep)
{
    setLookAndFeel (&lnf);

    for (auto [id, name] : std::initializer_list<std::pair<const char*, const char*>> {
             {"shape","SHAPE"},{"warp","WARP"},{"octave","OCTAVE"},{"semi","SEMI"},{"oscLevel","OSC"},{"sub","SUB"},{"click","CLICK"},
             {"pitchAmt","AMOUNT"},{"pitchDecay","DECAY"},
             {"cutoff","CUTOFF"},{"reso","RESO"},{"fenvAmt","ENV AMT"},{"fDrive","DRIVE"},{"keyTrack","KEY TRK"},
             {"fA","ATTACK"},{"fD","DECAY"},{"fS","SUSTAIN"},{"fR","RELEASE"},
             {"aA","ATTACK"},{"aD","DECAY"},{"aS","SUSTAIN"},{"aR","RELEASE"},
             {"drive","AMOUNT"},{"distMix","MIX"},
             {"gate","GATE"},{"swing","SWING"},{"glide","GLIDE"},
             {"lowCut","LOW CUT"},{"volume","VOLUME"} })
        knob (id, name);

    addAndMakeVisible (wave);
    addAndMakeVisible (steps);

    for (int i = 0; i < psy::kNumPatterns; ++i) patternBox.addItem (psy::kPatterns[i].name, i + 1);
    distBox.addItemList ({ "Soft", "Hard", "Fold", "Tube" }, 1);
    for (int i = 0; i < proc.getNumPrograms(); ++i) presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, dontSendNotification);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0 && idx != proc.getCurrentProgram()) proc.setCurrentProgram (idx);
    };

    for (auto* c : std::initializer_list<Component*> { &presetBox, &patternBox, &distBox, &rollToggle, &resetToggle })
        addAndMakeVisible (c);

    patternAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "pattern", patternBox);
    distAtt    = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "distType", distBox);
    rollAtt    = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "rollOn", rollToggle);
    resetAtt   = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "phaseReset", resetToggle);

    setSize (980, 600);
    startTimerHz (30);
}

PsyRollerEditor::~PsyRollerEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

ui::Knob* PsyRollerEditor::knob (const String& id, const String& name)
{
    auto k = std::make_unique<Knob> (proc.apvts, id, name);
    auto* raw = k.get();
    addAndMakeVisible (*raw);
    byId[id] = raw;
    knobs.push_back (std::move (k));
    return raw;
}

void PsyRollerEditor::timerCallback()
{
    wave.repaint();
    steps.repaint();
    if (proc.getCurrentProgram() != lastProgram)
    {
        lastProgram = proc.getCurrentProgram();
        presetBox.setSelectedId (lastProgram + 1, dontSendNotification);
    }
}

//==============================================================================
void PsyRollerEditor::paint (Graphics& g)
{
    g.setGradientFill (ColourGradient (Colour (0xff10101e), 0, 0, ui::bg, 0, (float) getHeight(), false));
    g.fillAll();

    // header
    auto head = getLocalBounds().removeFromTop (46).toFloat();
    g.setColour (Colour (0xff0d0d18));
    g.fillRect (head);
    g.setColour (ui::accent.withAlpha (0.6f));
    g.fillRect (head.removeFromBottom (1.5f));

    g.setFont (FontOptions (24.0f).withStyle ("Bold"));
    g.setColour (ui::accent.withAlpha (0.25f));
    g.drawText ("PSYROLLER", 17, 9, 300, 30, Justification::left);
    g.setColour (ui::accent);
    g.drawText ("PSYROLLER", 16, 8, 300, 30, Justification::left);
    g.setFont (FontOptions (11.0f));
    g.setColour (ui::text.withAlpha (0.55f));
    g.drawText ("psytrance bass synth", 168, 16, 200, 16, Justification::left);
    g.drawText ("PRESET", 560, 16, 60, 16, Justification::right);

    for (auto& s : sections)
    {
        auto r = s.area.toFloat();
        g.setColour (ui::panel);
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (ui::edge);
        g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);
        g.setColour (ui::accent2);
        g.fillRoundedRectangle (r.getX() + 10, r.getY() + 9, 3, 11, 1.5f);
        g.setColour (ui::text);
        g.setFont (FontOptions (12.0f).withStyle ("Bold"));
        g.drawText (s.title, (int) r.getX() + 18, (int) r.getY() + 6, 420, 16, Justification::left);
    }
}

void PsyRollerEditor::resized()
{
    sections.clear();
    auto section = [this] (const String& t, int x, int y, int w, int h)
    {
        sections.push_back ({ t, { x, y, w, h } });
        return Rectangle<int> (x + 8, y + 26, w - 16, h - 32);
    };
    auto row = [this] (Rectangle<int> area, std::initializer_list<const char*> ids)
    {
        const int w = area.getWidth() / (int) ids.size();
        for (auto* id : ids) byId[id]->setBounds (area.removeFromLeft (w));
    };

    presetBox.setBounds (628, 10, 336, 26);

    // row 1
    {
        auto a = section ("OSCILLATOR", 10, 56, 470, 196);
        wave.setBounds (a.removeFromLeft (168).reduced (2, 4));
        a.removeFromLeft (6);
        auto top = a.removeFromTop (a.getHeight() / 2);
        row (top, { "shape", "warp", "octave", "semi" });
        row (a,   { "oscLevel", "sub", "click" });
    }
    {
        auto a = section ("PITCH ENV", 490, 56, 130, 196);
        byId["pitchAmt"]->setBounds (a.removeFromTop (a.getHeight() / 2));
        byId["pitchDecay"]->setBounds (a);
    }
    {
        auto a = section ("FILTER  24dB LADDER", 630, 56, 340, 196);
        auto top = a.removeFromTop (a.getHeight() / 2);
        row (top, { "cutoff", "reso", "fenvAmt" });
        row (a.withTrimmedLeft (50).withTrimmedRight (50), { "fDrive", "keyTrack" });
    }
    // row 2
    row (section ("FILTER ENV", 10, 262, 330, 124), { "fA", "fD", "fS", "fR" });
    row (section ("AMP ENV", 350, 262, 330, 124), { "aA", "aD", "aS", "aR" });
    {
        auto a = section ("DRIVE", 690, 262, 280, 124);
        auto left = a.removeFromLeft (96);
        distBox.setBounds (left.withSizeKeepingCentre (88, 26));
        row (a, { "drive", "distMix" });
    }
    // row 3
    {
        auto a = section ("ROLL SEQUENCER  (synced to host tempo)", 10, 396, 740, 194);
        auto right = a.removeFromRight (240);
        row (right.withSizeKeepingCentre (240, 96), { "gate", "swing", "glide" });
        a.removeFromRight (12);
        auto ctl = a.removeFromTop (30);
        rollToggle.setBounds (ctl.removeFromLeft (80).reduced (0, 2));
        ctl.removeFromLeft (8);
        patternBox.setBounds (ctl.removeFromLeft (230).reduced (0, 2));
        ctl.removeFromLeft (8);
        resetToggle.setBounds (ctl.removeFromLeft (120).reduced (0, 2));
        a.removeFromTop (16);
        steps.setBounds (a.removeFromTop (100));
    }
    {
        auto a = section ("MASTER (MONO)", 760, 396, 210, 194);
        row (a.withSizeKeepingCentre (a.getWidth(), 100), { "lowCut", "volume" });
    }
}
