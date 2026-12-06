#include "PluginEditor.h"
#include <cmath>

using namespace juce;

// ===================================================================== look and feel
void JunoLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                        float a0, float a1, Slider&)
{
    const auto c = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).getCentre();
    const float R = (float) jmin (w, h) * 0.5f, kr = R * 0.62f;

    // escala de marcas ao redor do knob
    const int nt = 21;
    for (int i = 0; i < nt; ++i)
    {
        const float ang = a0 + ((float) i / (float) (nt - 1)) * (a1 - a0);
        const bool major = (i % 5 == 0);
        const float r1 = kr * 1.18f, r2 = kr * (major ? 1.58f : 1.42f);
        g.setColour (Colours::white.withAlpha (0.9f));
        g.drawLine (c.x + r1 * std::sin (ang), c.y - r1 * std::cos (ang),
                    c.x + r2 * std::sin (ang), c.y - r2 * std::cos (ang), jmax (1.f, R * (major ? 0.05f : 0.035f)));
    }

    // corpo do knob
    g.setGradientFill (ColourGradient (Colour (0xff4a4a4d), c.x - kr * 0.5f, c.y - kr * 0.6f,
                                       Colour (0xff0b0b0c), c.x + kr, c.y + kr, true));
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2.f, kr * 2.f);
    for (int i = 0; i < 36; ++i)    // serrilha
    {
        const float ang = (float) i / 36.f * MathConstants<float>::twoPi;
        g.setColour (Colours::black.withAlpha (0.55f));
        g.drawLine (c.x + kr * 0.88f * std::sin (ang), c.y - kr * 0.88f * std::cos (ang),
                    c.x + kr * std::sin (ang), c.y - kr * std::cos (ang), 1.2f);
    }
    g.setColour (Colour (0xffa9a9ac));
    g.drawEllipse (c.x - kr, c.y - kr, kr * 2.f, kr * 2.f, jmax (1.f, R * 0.04f));
    g.setColour (Colour (0xff1e1e20));
    g.fillEllipse (c.x - kr * 0.62f, c.y - kr * 0.62f, kr * 1.24f, kr * 1.24f);

    const float ang = a0 + pos * (a1 - a0);
    g.setColour (Colours::white);
    g.drawLine (c.x + kr * 0.12f * std::sin (ang), c.y - kr * 0.12f * std::cos (ang),
                c.x + kr * 0.92f * std::sin (ang), c.y - kr * 0.92f * std::cos (ang), jmax (2.f, R * 0.075f));
}

// ===================================================================== knob com MIDI learn
LearnKnob::LearnKnob (JunoDiAudioProcessor& p, const String& id, LookAndFeel& laf) : proc (p), pid (id)
{
    setLookAndFeel (&laf);
    setSliderStyle (Slider::RotaryVerticalDrag);
    setTextBoxStyle (Slider::NoTextBox, true, 0, 0);
    setRotaryParameters (1.25f * MathConstants<float>::pi, 2.75f * MathConstants<float>::pi, true);
    setMouseDragSensitivity (220);
    attachment = std::make_unique<SliderParameterAttachment> (*p.apvts.getParameter (id), *this, nullptr);
}

void LearnKnob::mouseDown (const MouseEvent& e)
{
    if (e.mods.isPopupMenu()) { showLearnMenu (proc, pid, this); return; }
    Slider::mouseDown (e);
}

void LearnKnob::paintOverChildren (Graphics& g)
{
    if (proc.isLearning (pid))
    {
        g.setColour (Colours::red.withAlpha (0.85f));
        g.drawEllipse (getLocalBounds().toFloat().reduced (2.f), 2.5f);
    }
}

// ===================================================================== botoes
PanelButton::PanelButton (JunoDiAudioProcessor& p, const panel::BtnDef& d)
    : id (d.id), kind (d.kind), hasParam (d.param), proc (p) {}

PanelButton::PanelButton (JunoDiAudioProcessor& p, const String& i, panel::Kind k, bool g)
    : id (i), kind (k), grid (g), proc (p) {}

void PanelButton::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat().reduced (1.f);
    const bool on = hasParam ? proc.getParam (id) > 0.5f : lit;
    const Colour top (down ? 0xff49494c : 0xff7a7a7d), bot (down ? 0xff39393b : 0xff515154);
    g.setGradientFill (ColourGradient (top, 0.f, b.getY(), bot, 0.f, b.getBottom(), false));
    g.fillRoundedRectangle (b, b.getHeight() * 0.12f);
    g.setColour (Colour (0xff161617));
    g.drawRoundedRectangle (b, b.getHeight() * 0.12f, 1.3f);

    if (grid)
    {
        g.setColour (on ? Colour (0xffffa22a) : Colour (0xff2a2a2c));
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c)
                g.fillEllipse (b.getCentreX() + ((float) c - 1.f) * b.getWidth() * 0.12f - 1.5f,
                               b.getCentreY() + ((float) r - 1.f) * b.getHeight() * 0.14f - 1.5f, 3.f, 3.f);
        if (on) { g.setColour (Colour (0xffffa22a).withAlpha (0.8f)); g.drawRoundedRectangle (b.reduced (1.5f), 3.f, 1.5f); }
    }
    else
    {
        Rectangle<float> led (b.getCentreX() - b.getWidth() * 0.22f, b.getY() + b.getHeight() * 0.2f,
                              b.getWidth() * 0.44f, jmax (2.f, b.getHeight() * 0.13f));
        if (on) { g.setColour (Colour (0xffffa22a).withAlpha (0.35f)); g.fillRoundedRectangle (led.expanded (2.f), 3.f); }
        g.setColour (on ? Colour (0xffffb24a) : Colour (0xff2a2a2c));
        g.fillRoundedRectangle (led, 1.5f);
    }
    if (proc.isLearning (id))
    {
        g.setColour (Colours::red);
        g.drawRoundedRectangle (b, 3.f, 2.f);
    }
}

void PanelButton::setParam (bool on)
{
    if (auto* p = proc.apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (on ? 1.f : 0.f);
        p->endChangeGesture();
    }
}

void PanelButton::mouseDown (const MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        if (hasParam) showLearnMenu (proc, id, this);
        return;
    }
    down = true;
    if (onPress) onPress();
    if (hasParam)
    {
        if (kind == panel::Momentary) setParam (true);
        else if (kind == panel::Toggle) setParam (proc.getParam (id) < 0.5f);
    }
    repaint();
}

void PanelButton::mouseUp (const MouseEvent&)
{
    if (! down) return;
    down = false;
    if (hasParam && kind == panel::Momentary) setParam (false);
    if (onRelease) onRelease();
    repaint();
}

// ===================================================================== dial
void DialWheel::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat().reduced (2.f);
    const auto c = b.getCentre();
    const float r = jmin (b.getWidth(), b.getHeight()) * 0.5f;
    g.setGradientFill (ColourGradient (Colour (0xff5b5b5e), c.x - r * 0.5f, c.y - r * 0.6f,
                                       Colour (0xff1c1c1e), c.x + r, c.y + r, true));
    g.fillEllipse (c.x - r, c.y - r, r * 2.f, r * 2.f);
    g.setColour (Colour (0xff0d0d0e));
    g.drawEllipse (c.x - r, c.y - r, r * 2.f, r * 2.f, 2.f);
    for (int i = 0; i < 48; ++i)
    {
        const float a = angle + (float) i / 48.f * MathConstants<float>::twoPi;
        g.setColour (Colours::black.withAlpha (0.35f));
        g.drawLine (c.x + r * 0.93f * std::sin (a), c.y - r * 0.93f * std::cos (a),
                    c.x + r * std::sin (a), c.y - r * std::cos (a), 1.2f);
    }
    const float dx = c.x + r * 0.55f * std::sin (angle), dy = c.y - r * 0.55f * std::cos (angle);
    g.setGradientFill (ColourGradient (Colour (0xff111112), dx, dy, Colour (0xff3b3b3e), dx + 8.f, dy + 8.f, true));
    g.fillEllipse (dx - r * 0.2f, dy - r * 0.2f, r * 0.4f, r * 0.4f);
}

void DialWheel::step (int n)
{
    if (n == 0) return;
    angle += (float) n * 0.22f;
    repaint();
    if (onStep) onStep (n);
}

void DialWheel::mouseDrag (const MouseEvent& e)
{
    accum += (e.position.x - lastX) - (e.position.y - lastY);
    lastX = e.position.x; lastY = e.position.y;
    const int n = (int) (accum / 9.f);
    if (n != 0) { accum -= (float) n * 9.f; step (e.mods.isShiftDown() ? n * 10 : n); }
}

void DialWheel::mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w)
{
    step ((w.deltaY > 0 ? 1 : -1) * (e.mods.isShiftDown() ? 10 : 1));
}

// ===================================================================== LCD
void LcdDisplay::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setGradientFill (ColourGradient (Colour (0xff1d2226), 0.f, b.getY(), Colour (0xff0e1113), 0.f, b.getBottom(), false));
    g.fillRoundedRectangle (b, 5.f);
    g.setColour (Colour (0xff050505));
    g.drawRoundedRectangle (b.reduced (1.f), 5.f, 2.f);
    const float lineH = b.getHeight() / 3.4f;
    g.setFont (Font (Font::getDefaultMonospacedFontName(), lineH * 0.9f, Font::plain));
    for (int i = 0; i < 3; ++i)
    {
        String t = i < lines.size() ? lines[i] : String();
        if (i == 1 && message.isNotEmpty()) t = message;
        g.setColour (Colour (i == 0 ? 0xffe6eef4 : 0xffa9bcc8));
        g.drawText (t, Rectangle<float> (b.getX() + b.getWidth() * 0.06f, b.getY() + lineH * (0.35f + (float) i * 1.05f),
                                         b.getWidth() * 0.9f, lineH), Justification::centredLeft, false);
    }
}

// ===================================================================== D BEAM
void BeamPad::update (const MouseEvent& e)
{
    value = jlimit (0.f, 1.f, 1.f - e.position.y / (float) jmax (1, getHeight()));
    active = true;
    proc.setDBeam (true, value);
    repaint();
}

void BeamPad::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setColour (Colour (0xff1b1b1d));
    g.fillRoundedRectangle (b, 8.f);
    for (int i = 0; i < 2; ++i)
    {
        const float cx = b.getWidth() * (0.3f + 0.4f * (float) i), cy = b.getCentreY(), r = b.getHeight() * 0.3f;
        g.setGradientFill (ColourGradient (active ? Colour (0xffff7a5a) : Colour (0xff7a2a32), cx - r * 0.3f, cy - r * 0.3f,
                                           Colour (0xff160a0c), cx + r, cy + r, true));
        g.fillEllipse (cx - r, cy - r, r * 2.f, r * 2.f);
        g.setColour (Colour (0xff4a4a4d));
        g.drawEllipse (cx - r, cy - r, r * 2.f, r * 2.f, 1.5f);
    }
}

// ===================================================================== alavanca pitch bend / modulation
void LeverPad::post (MidiMessage m)
{
    m.setTimeStamp (Time::getMillisecondCounterHiRes() * 0.001);
    proc.uiMidi.addMessageToQueue (m);
}

void LeverPad::move (const MouseEvent& e)
{
    px = jlimit (-1.f, 1.f, (e.position.x - (float) getWidth() * 0.5f) / ((float) getWidth() * 0.5f));
    py = jlimit (-1.f, 1.f, ((float) getHeight() * 0.5f - e.position.y) / ((float) getHeight() * 0.5f));
    dragging = true;
    post (MidiMessage::pitchWheel (1, 8192 + (int) (px * 8191.f)));
    post (MidiMessage::controllerEvent (1, 1, py > 0.f ? (int) (py * 127.f) : 0));
    repaint();
}

void LeverPad::mouseUp (const MouseEvent&)
{
    px = py = 0.f; dragging = false;
    post (MidiMessage::pitchWheel (1, 8192));
    post (MidiMessage::controllerEvent (1, 1, 0));
    repaint();
}

void LeverPad::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setColour (Colour (0xff1a1a1c));
    g.fillRoundedRectangle (b, 22.f);
    g.setColour (Colour (0xff070708));
    g.drawRoundedRectangle (b.reduced (1.f), 22.f, 2.f);
    g.setColour (Colour (0xff3a3a3d));
    g.drawLine (b.getX() + 14.f, b.getCentreY(), b.getRight() - 14.f, b.getCentreY(), 1.f);
    g.drawLine (b.getCentreX(), b.getY() + 14.f, b.getCentreX(), b.getBottom() - 14.f, 1.f);
    const float cx = b.getCentreX() + px * b.getWidth() * 0.4f, cy = b.getCentreY() - py * b.getHeight() * 0.4f;
    const float r = jmin (b.getWidth(), b.getHeight()) * 0.15f;
    g.setGradientFill (ColourGradient (Colour (0xff6c6c70), cx - r * 0.4f, cy - r * 0.4f, Colour (0xff202022), cx + r, cy + r, true));
    g.fillEllipse (cx - r, cy - r, r * 2.f, r * 2.f);
}

// ===================================================================== editor
JunoDiAudioProcessorEditor::JunoDiAudioProcessorEditor (JunoDiAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p), beam (p), lever (p),
      keyboard (p.keyboardState, MidiKeyboardComponent::horizontalKeyboard)
{
    for (auto& k : panel::knobs)
    {
        knobs.push_back (std::make_unique<LearnKnob> (p, k.id, laf));
        addAndMakeVisible (*knobs.back());
        lastKnob.push_back (p.getParam (k.id));
    }

    for (auto& d : panel::buttons)
    {
        auto b = std::make_unique<PanelButton> (p, d);
        auto* raw = b.get();
        const String id (d.id);
        if (id == "menu")
            raw->onPress = [this] { showMainMenu(); };
        else if (id == "transposeBtn")
        {
            raw->onPress   = [this] { transposeHeld = true; transposeUsed = false; };
            raw->onRelease = [this] { transposeHeld = false; if (! transposeUsed) proc.setParamValue ("transposeOn", proc.getParam ("transposeOn") > 0.5f ? 0.f : 1.f); };
        }
        else if (id == "octDown")
        {
            raw->onPress = [this]
            {
                downHeld = true;
                if (transposeHeld) { transposeUsed = true; proc.transposeStep (-1); lcd.flash ("Transpose " + String ((int) proc.getParam ("transpose"))); }
                else if (upHeld) proc.octaveStep (0);
                else proc.octaveStep (-1);
            };
            raw->onRelease = [this] { downHeld = false; };
        }
        else if (id == "octUp")
        {
            raw->onPress = [this]
            {
                upHeld = true;
                if (transposeHeld) { transposeUsed = true; proc.transposeStep (1); lcd.flash ("Transpose +" + String ((int) proc.getParam ("transpose"))); }
                else if (downHeld) proc.octaveStep (0);
                else proc.octaveStep (1);
            };
            raw->onRelease = [this] { upHeld = false; };
        }
        addAndMakeVisible (*raw);
        buttons.push_back (std::move (b));
    }

    for (int i = 0; i < 10; ++i)
    {
        auto b = std::make_unique<PanelButton> (p, "tone" + String (i), panel::Action, true);
        b->onPress = [this, i] { proc.selectCategory (i); };
        addAndMakeVisible (*b);
        toneButtons.push_back (std::move (b));
    }

    dial.onStep = [this] (int n) { proc.stepTone (n); };
    addAndMakeVisible (lcd);
    addAndMakeVisible (dial);
    addAndMakeVisible (beam);
    addAndMakeVisible (lever);

    keyboard.setAvailableRange (36, 96);
    keyboard.setLowestVisibleKey (36);
    keyboard.setScrollButtonsVisible (false);
    keyboard.setOctaveForMiddleC (4);
    keyboard.setVelocity (0.85f, true);
    keyboard.setWantsKeyboardFocus (false);
    addAndMakeVisible (keyboard);

    constrainer.setFixedAspectRatio ((double) panel::W / (double) panel::H);
    constrainer.setSizeLimits (715, 207, 2860, 830);
    setConstrainer (&constrainer);
    setResizable (true, true);
    setSize (1430, (int) (1430.f * panel::H / panel::W));
    startTimerHz (30);
}

JunoDiAudioProcessorEditor::~JunoDiAudioProcessorEditor() { stopTimer(); }

Rectangle<int> JunoDiAudioProcessorEditor::ctr (float cx, float cy, float w, float h) const
{
    return Rectangle<float> ((cx - w * 0.5f) * scale, (cy - h * 0.5f) * scale, w * scale, h * scale).toNearestInt();
}

Rectangle<int> JunoDiAudioProcessorEditor::box (const panel::Rect& r) const
{
    return Rectangle<float> (r.x * scale, r.y * scale, r.w * scale, r.h * scale).toNearestInt();
}

void JunoDiAudioProcessorEditor::resized()
{
    scale = (float) getWidth() / panel::W;
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const auto& k = panel::knobs[i];
        const float s = (k.r + 16.f) * 2.f;
        knobs[i]->setBounds (ctr (k.x, k.y, s, s));
    }
    for (size_t i = 0; i < buttons.size(); ++i)
    {
        const auto& d = panel::buttons[i];
        buttons[i]->setBounds (ctr (d.x, d.y, d.w, d.h));
    }
    for (size_t i = 0; i < toneButtons.size(); ++i)
        toneButtons[i]->setBounds (ctr (panel::toneX0 + panel::toneDX * (float) i, panel::toneY, panel::toneW, panel::toneH));
    lcd.setBounds (box (panel::lcd));
    dial.setBounds (box (panel::dial));
    beam.setBounds (box (panel::beam));
    lever.setBounds (box (panel::lever));
    keyboard.setBounds (box (panel::keys));
    keyboard.setKeyWidth (66.f * scale);
    lastSplit = -1;
}

void JunoDiAudioProcessorEditor::timerCallback()
{
    for (auto& b : buttons)
    {
        if (b->id == "transposeBtn") b->setLit (proc.getParam ("transposeOn") > 0.5f);
        if (b->id == "octDown")      b->setLit (proc.getParam ("octave") < -0.5f);
        if (b->id == "octUp")        b->setLit (proc.getParam ("octave") > 0.5f);
        b->repaint();
    }
    for (size_t i = 0; i < toneButtons.size(); ++i)
    {
        toneButtons[i]->setLit (proc.category.load() == (int) i);
        toneButtons[i]->repaint();
    }

    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const float v = proc.getParam (panel::knobs[i].id);
        if (std::abs (v - lastKnob[i]) > 1e-4f)
        {
            lastKnob[i] = v;
            if (auto* p = proc.apvts.getParameter (panel::knobs[i].id))
                lcd.flash (p->getName (24) + ": " + p->getCurrentValueAsText());
        }
        if (proc.isLearning (panel::knobs[i].id) != (lastLearning)) knobs[i]->repaint();
    }
    const bool learning = proc.anyLearning();
    if (learning) lcd.flash ("Mova um controle MIDI...");
    lastLearning = learning;

    lcd.setLines (proc.getDisplayLines());
    lcd.tick();

    const int sp = (int) proc.getParam ("splitPoint");
    if (sp != lastSplit) { lastSplit = sp; repaint(); }
}

void JunoDiAudioProcessorEditor::paint (Graphics& g)
{
    g.fillAll (Colour (0xff161617));
    g.saveState();
    g.addTransform (AffineTransform::scale (scale));
    drawPanel (g);
    g.restoreState();
}

float JunoDiAudioProcessorEditor::keyX (int note) const
{
    int whites = 0;
    auto isWhite = [] (int n) { const int m = n % 12; return m == 0 || m == 2 || m == 4 || m == 5 || m == 7 || m == 9 || m == 11; };
    for (int n = 36; n < note; ++n) if (isWhite (n)) ++whites;
    return panel::keys.x + (float) whites * 66.f + (isWhite (note) ? 33.f : 0.f);
}

// ===================================================================== desenho do painel
namespace
{
    void txt (Graphics& g, const String& s, float cx, float cy, float size, Colour c, bool bold = true,
              Justification j = Justification::centred, float w = 220.f)
    {
        g.setColour (c);
        g.setFont (Font (size, bold ? Font::bold : Font::plain));
        g.drawFittedText (s, Rectangle<int> ((int) (cx - w * 0.5f), (int) (cy - size * 1.6f), (int) w, (int) (size * 3.2f)), j, 3, 1.f);
    }

    void section (Graphics& g, float x0, float x1, const char* title, bool whiteHeader)
    {
        g.setColour (Colour (0xff303032));
        g.fillRect (x0, 85.f, x1 - x0, 270.f);
        g.setColour (Colour (0xff1b1b1c));
        g.drawRect (x0, 85.f, x1 - x0, 270.f, 2.f);
        if (whiteHeader) { g.setColour (Colours::white); g.fillRect (x0, 85.f, x1 - x0, 22.f); g.fillRect (x0, 349.f, x1 - x0, 6.f); }
        else             { g.setColour (Colour (0xff59595c)); g.fillRect (x0, 85.f, x1 - x0, 22.f); }
        txt (g, title, (x0 + x1) * 0.5f, 96.f, 17.f, whiteHeader ? Colours::black : Colours::white, true, Justification::centred, x1 - x0);
    }
}

void JunoDiAudioProcessorEditor::drawPanel (Graphics& g)
{
    using namespace panel;
    const Colour white (0xffffffff), grey (0xffa6a6a9);

    // corpo
    g.setGradientFill (ColourGradient (Colour (0xff4d4d50), 0.f, 0.f, Colour (0xff29292b), 0.f, 398.f, false));
    g.fillRoundedRectangle (0.f, 0.f, W, 398.f, 16.f);
    g.setColour (Colour (0xff0e0e0f));
    g.drawRoundedRectangle (1.f, 1.f, W - 2.f, 396.f, 16.f, 2.f);

    // rotulos dos conectores do painel traseiro
    const struct { const char* t; float x; } jacks[] = {
        { "POWER", 302.f }, { "DC IN", 357.f }, { "USB\nCOMPUTER", 626.f }, { "PHONES", 888.f }, { "L/MONO", 940.f },
        { "R", 993.f }, { "EXT\nINPUT", 1088.f }, { "MIC\nINPUT", 1130.f }, { "HOLD\nPEDAL", 1187.f },
        { "IN", 1252.f }, { "MIDI", 1285.f }, { "OUT", 1318.f }, { "LCD CONTRAST", 1400.f } };
    for (auto& j : jacks) txt (g, j.t, j.x, 44.f, 12.f, grey, true, Justification::centred, 120.f);
    txt (g, "OUTPUT", 967.f, 56.f, 12.f, grey);

    // entrada USB
    g.setColour (Colour (0xff1e1e20)); g.fillRect (80.f, 85.f, 280.f, 270.f);
    g.setGradientFill (ColourGradient (Colour (0xff6a6a6d), 150.f, 100.f, Colour (0xff343436), 300.f, 330.f, false));
    g.fillRoundedRectangle (150.f, 98.f, 150.f, 225.f, 14.f);
    txt (g, "USB MEMORY", 225.f, 346.f, 13.f, grey);

    // secoes
    section (g, 363.f, 517.f, "D BEAM", true);
    section (g, 523.f, 623.f, "VOLUME", true);
    section (g, 628.f, 803.f, "MODE/MIC", false);
    section (g, 810.f, 975.f, "KEYBOARD", false);
    g.setColour (Colour (0xff303032)); g.fillRect (985.f, 85.f, 130.f, 270.f);
    g.setColour (Colour (0xff1b1b1c)); g.drawRect (985.f, 85.f, 130.f, 270.f, 2.f);
    g.setColour (Colour (0xff202022)); g.fillRect (1122.f, 85.f, 643.f, 165.f);
    g.setColour (Colour (0xff2b2b2d)); g.fillRect (1122.f, 250.f, 643.f, 105.f);
    g.setColour (Colour (0xff303032)); g.fillRect (1765.f, 85.f, 192.f, 270.f);
    g.setColour (Colour (0xff1b1b1c)); g.drawRect (1765.f, 85.f, 192.f, 270.f, 2.f);
    section (g, 1962.f, 2145.f, "SONG PLAYER", false);
    section (g, 2150.f, 2790.f, "SOUND MODIFY", false);

    // D BEAM
    g.setColour (Colour (0xff1b1b1d)); g.fillRoundedRectangle (400.f, 112.f, 90.f, 44.f, 8.f);
    txt (g, "SOLO\nSYNTH", 420.f, 242.f, 11.f, white); txt (g, "EXPRESSION", 465.f, 245.f, 11.f, white, true, Justification::centred, 70.f);

    // VOLUME
    txt (g, "MIN", 540.f, 312.f, 11.f, white); txt (g, "MAX", 592.f, 312.f, 11.f, white);

    // MODE/MIC
    g.setColour (white);
    g.drawLine (650.f, 218.f, 686.f, 218.f, 1.5f); g.drawLine (742.f, 218.f, 780.f, 218.f, 1.5f);
    txt (g, "MIC IN", 714.f, 218.f, 13.f, white);
    txt (g, "MIN", 655.f, 312.f, 11.f, white); txt (g, "MAX", 712.f, 312.f, 11.f, white);
    g.setColour (Colour (0xff6a6a6d)); g.fillRect (737.f, 142.f, 44.f, 13.f);
    txt (g, "PREVIEW", 759.f, 149.f, 10.f, white, true, Justification::centred, 60.f);

    // KEYBOARD
    g.setColour (white);
    g.drawLine (847.f, 303.f, 934.f, 303.f, 1.5f);
    txt (g, "OCTAVE", 912.f, 262.f, 11.f, white); g.drawLine (884.f, 262.f, 890.f, 262.f, 1.f);
    txt (g, "-", 890.f, 320.f, 14.f, white); txt (g, "+", 934.f, 320.f, 14.f, white);

    // NUMERIC / FAVORITE / BATTERY
    g.setColour (Colour (0xff2a2a2c)); g.fillEllipse (1043.f, 170.f, 12.f, 12.f);
    g.setColour (white); g.drawLine (1010.f, 160.f, 1088.f, 160.f, 1.f); g.drawLine (1010.f, 160.f, 1010.f, 190.f, 1.f); g.drawLine (1088.f, 160.f, 1088.f, 190.f, 1.f);
    txt (g, "BATTERY", 1049.f, 150.f, 10.f, white, true, Justification::centred, 80.f);
    txt (g, "FAVORITE", 1049.f, 262.f, 11.f, white);
    txt (g, "WRITE", 1908.f, 126.f, 11.f, white, true, Justification::centred, 60.f);

    // cursores (setas)
    g.setColour (Colour (0xffd0d0d3));
    auto arrow = [&] (float cx, float cy, float dx, float dy)
    {
        Path p; p.addTriangle (cx + dx * 6.f, cy + dy * 6.f, cx - dy * 5.f - dx * 4.f, cy + dx * 5.f - dy * 4.f, cx + dy * 5.f - dx * 4.f, cy - dx * 5.f - dy * 4.f);
        g.fillPath (p);
    };
    arrow (1861.f, 185.f, 0, -1); arrow (1861.f, 238.f, 0, 1); arrow (1813.f, 211.f, -1, 0); arrow (1909.f, 211.f, 1, 0);

    // botoes TONE
    for (int i = 0; i < 10; ++i)
    {
        const float x = toneX0 + toneDX * (float) i;
        txt (g, toneNames[i], x, toneY - 36.f, 10.5f, white, true, Justification::centred, 70.f);
        txt (g, String (i), x, toneY + 40.f, 12.f, white);
    }
    g.setColour (white);
    g.drawLine (1160.f, 337.f, 1160.f, 345.f, 1.f);

    // SONG PLAYER
    txt (g, "DEMO", 2016.f, 340.f, 10.f, white, true, Justification::centred, 50.f);
    g.setColour (Colours::black); g.fillRect (1996.f, 340.f, 40.f, 14.f);
    txt (g, "DEMO", 2016.f, 347.f, 10.f, white, true, Justification::centred, 50.f);

    // SOUND MODIFY
    g.setColour (white);
    g.drawLine (2185.f, 142.f, 2208.f, 142.f, 1.f); g.drawLine (2266.f, 142.f, 2303.f, 142.f, 1.f);
    txt (g, "ENVELOPE", 2246.f, 142.f, 11.f, white);

    // logotipo (texto proprio - sem arte da Roland)
    txt (g, "Roland", 2640.f, 150.f, 40.f, white, true, Justification::centred, 260.f);
    txt (g, "JUNO-Di", 2630.f, 205.f, 46.f, white, true, Justification::centred, 330.f);
    txt (g, "MOBILE SYNTHESIZER WITH SONG PLAYER", 2625.f, 245.f, 13.f, white, true, Justification::centred, 360.f);
    g.setColour (Colours::black); g.fillRoundedRectangle (2720.f, 326.f, 50.f, 32.f, 4.f);
    txt (g, "GENERAL\nMIDI 2", 2745.f, 342.f, 10.f, white, true, Justification::centred, 60.f);

    // rotulos dos knobs e botoes
    for (auto& k : panel::knobs)
        if (String (k.label).isNotEmpty())
            txt (g, k.label, k.x, k.y - k.r - 24.f, 12.f, white, true, Justification::centred, 110.f);
    for (auto& d : panel::buttons)
        if (String (d.label).isNotEmpty() && String (d.id) != "preview")
            g.setColour (white), g.setFont (Font (10.5f, Font::bold)),
            g.drawFittedText (d.label, Rectangle<int> ((int) (d.x - 60.f), (int) (d.y - d.h * 0.5f - 34.f), 120, 31),
                              Justification::centredBottom, 2, 1.f);

    // marcador de split
    const float sx = keyX (jlimit (36, 96, (int) proc.getParam ("splitPoint")));
    txt (g, "SPLIT", sx, 385.f, 11.f, white);
    Path tri; tri.addTriangle (sx - 7.f, 396.f, sx + 7.f, 396.f, sx, 407.f);
    g.setColour (white); g.fillPath (tri);

    // alavanca
    g.setColour (Colour (0xff252527)); g.fillRoundedRectangle (92.f, 425.f, 250.f, 235.f, 20.f);
    txt (g, "PITCH BEND / MODULATION", 217.f, 668.f, 12.f, grey, true, Justification::centred, 260.f);
}

// ===================================================================== menu
void JunoDiAudioProcessorEditor::showMainMenu()
{
    PopupMenu m;
    m.addItem (1, "Carregar SoundFont (.sf2)...");
    m.addSeparator();

    PopupMenu sp;
    static const struct { const char* n; int v; } pts[] = { { "C3", 48 }, { "F3", 53 }, { "G3", 55 }, { "C4", 60 }, { "E4", 64 }, { "G4", 67 }, { "C5", 72 } };
    for (auto& p : pts) sp.addItem (100 + p.v, p.n, true, (int) proc.getParam ("splitPoint") == p.v);
    sp.addSeparator();
    sp.addItem (2, "Definir tocando uma tecla");
    m.addSubMenu ("Split point", sp);

    auto choice = [&] (const char* title, int base, const StringArray& names, const char* pid)
    {
        PopupMenu sub;
        for (int i = 0; i < names.size(); ++i) sub.addItem (base + i, names[i], true, (int) proc.getParam (pid) == i);
        m.addSubMenu (title, sub);
    };
    choice ("Arpeggio - estilo", 200, { "Up", "Down", "Up/Down", "Random" }, "arpStyle");
    choice ("Arpeggio - grade", 210, { "1/8", "1/16", "1/32" }, "arpRate");
    choice ("Chord Memory - forma", 220, { "Maior", "Menor", "7", "Maj7", "m7", "Quinta (power)", "sus4", "Oitava" }, "chordForm");
    choice ("D Beam [ASSIGNABLE]", 230, { "Modulation", "Cutoff", "Resonance", "Reverb", "Pitch Bend Up" }, "assignFn");

    m.addSeparator();
    m.addItem (301, "Mostrar atribuicoes MIDI (assign)...");
    m.addItem (300, "Limpar todas as atribuicoes MIDI");
    m.addItem (302, "Cancelar MIDI learn");
    m.addSeparator();
    m.addItem (900, "Sobre");

    Component::SafePointer<JunoDiAudioProcessorEditor> safe (this);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (buttons.empty() ? (Component*) this : (Component*) buttons[3].get()),
                     [safe] (int r)
    {
        if (safe == nullptr || r == 0) return;
        auto& p = safe->proc;
        if (r == 1)
        {
            safe->chooser = std::make_unique<FileChooser> ("Escolha um SoundFont", File::getSpecialLocation (File::userDocumentsDirectory), "*.sf2");
            safe->chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                                        [&p] (const FileChooser& fc) { auto f = fc.getResult(); if (f.existsAsFile()) p.loadSoundFont (f); });
        }
        else if (r == 2) { p.splitLearn = true; safe->lcd.flash ("Toque a tecla do split"); }
        else if (r >= 148 && r <= 196) p.setParamValue ("splitPoint", (float) (r - 100));
        else if (r >= 200 && r < 210) p.setParamValue ("arpStyle", (float) (r - 200));
        else if (r >= 210 && r < 220) p.setParamValue ("arpRate", (float) (r - 210));
        else if (r >= 220 && r < 230) p.setParamValue ("chordForm", (float) (r - 220));
        else if (r >= 230 && r < 240) p.setParamValue ("assignFn", (float) (r - 230));
        else if (r == 300) p.clearAllLearn();
        else if (r == 302) p.cancelLearn();
        else if (r == 301)
        {
            auto a = p.getAllAssignments();
            AlertWindow::showMessageBoxAsync (MessageBoxIconType::InfoIcon, "Atribuicoes MIDI",
                                              a.isEmpty() ? String ("Nenhuma atribuicao. Clique com o botao direito em um knob ou botao.") : a.joinIntoString ("\n"));
        }
        else if (r == 900)
            AlertWindow::showMessageBoxAsync (MessageBoxIconType::InfoIcon, "JunoDi VST",
                                              "Instrumento VST3 inspirado no painel do JUNO-Di.\nMotor de som: SoundFont (TinySoundFont).\nBotao direito em qualquer controle = MIDI learn.");
    });
}
