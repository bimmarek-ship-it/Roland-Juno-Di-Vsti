#pragma once
#include "PluginProcessor.h"
#include "Panel.h"

// ---------------------------------------------------------------- menu de MIDI learn (botao direito)
inline void showLearnMenu (JunoDiAudioProcessor& proc, const juce::String& pid, juce::Component* target)
{
    auto* param = proc.apvts.getParameter (pid);
    juce::PopupMenu m;
    m.addSectionHeader (param != nullptr ? param->getName (40) : pid);
    m.addItem (1, "Atribuir MIDI CC (assign / learn)...");
    m.addItem (2, "Remover atribuicao  [" + proc.getAssignmentText (pid) + "]");
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (target),
                     [&proc, pid] (int r) { if (r == 1) proc.beginLearn (pid); else if (r == 2) proc.clearLearn (pid); });
}

// ---------------------------------------------------------------- look and feel dos knobs
class JunoLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
};

class LearnKnob : public juce::Slider
{
public:
    LearnKnob (JunoDiAudioProcessor& p, const juce::String& id, juce::LookAndFeel& laf);
    void mouseDown (const juce::MouseEvent& e) override;
    void paintOverChildren (juce::Graphics& g) override;
    JunoDiAudioProcessor& proc;
    juce::String pid;
private:
    std::unique_ptr<juce::SliderParameterAttachment> attachment;
};

class PanelButton : public juce::Component
{
public:
    PanelButton (JunoDiAudioProcessor& p, const panel::BtnDef& d);
    PanelButton (JunoDiAudioProcessor& p, const juce::String& id, panel::Kind k, bool grid);   // botoes de tom
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void setLit (bool b) { lit = b; }
    std::function<void()> onPress, onRelease;
    juce::String id;
    panel::Kind kind;
    bool hasParam = false, grid = false;
private:
    void setParam (bool on);
    JunoDiAudioProcessor& proc;
    bool down = false, lit = false;
};

class DialWheel : public juce::Component
{
public:
    std::function<void (int)> onStep;
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override { lastY = e.position.y; lastX = e.position.x; }
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override;
private:
    void step (int n);
    float lastX = 0, lastY = 0, accum = 0, angle = 0;
};

class LcdDisplay : public juce::Component
{
public:
    void setLines (const juce::StringArray& l) { if (l != lines) { lines = l; repaint(); } }
    void flash (const juce::String& msg) { message = msg; until = juce::Time::getMillisecondCounter() + 1400; repaint(); }
    void tick() { if (message.isNotEmpty() && juce::Time::getMillisecondCounter() > until) { message.clear(); repaint(); } }
    void paint (juce::Graphics& g) override;
private:
    juce::StringArray lines;
    juce::String message;
    juce::uint32 until = 0;
};

class BeamPad : public juce::Component
{
public:
    explicit BeamPad (JunoDiAudioProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override { update (e); }
    void mouseDrag (const juce::MouseEvent& e) override { update (e); }
    void mouseUp (const juce::MouseEvent&) override { proc.setDBeam (false, 0.f); active = false; repaint(); }
private:
    void update (const juce::MouseEvent& e);
    JunoDiAudioProcessor& proc;
    bool active = false;
    float value = 0.f;
};

class LeverPad : public juce::Component
{
public:
    explicit LeverPad (JunoDiAudioProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override { move (e); }
    void mouseDrag (const juce::MouseEvent& e) override { move (e); }
    void mouseUp (const juce::MouseEvent&) override;
private:
    void move (const juce::MouseEvent& e);
    void post (juce::MidiMessage m);
    JunoDiAudioProcessor& proc;
    float px = 0.f, py = 0.f;
    bool dragging = false;
};

// ---------------------------------------------------------------- editor
class JunoDiAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit JunoDiAudioProcessorEditor (JunoDiAudioProcessor&);
    ~JunoDiAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void drawPanel (juce::Graphics&);
    void showMainMenu();
    juce::Rectangle<int> ctr (float cx, float cy, float w, float h) const;
    juce::Rectangle<int> box (const panel::Rect& r) const;
    float keyX (int note) const;

    JunoDiAudioProcessor& proc;
    JunoLookAndFeel laf;
    juce::ComponentBoundsConstrainer constrainer;
    float scale = 0.5f;

    std::vector<std::unique_ptr<LearnKnob>> knobs;
    std::vector<std::unique_ptr<PanelButton>> buttons, toneButtons;
    std::vector<float> lastKnob;
    DialWheel dial;
    LcdDisplay lcd;
    BeamPad beam;
    LeverPad lever;
    juce::MidiKeyboardComponent keyboard;
    std::unique_ptr<juce::FileChooser> chooser;

    bool transposeHeld = false, transposeUsed = false, downHeld = false, upHeld = false;
    int lastSplit = -1;
    bool lastLearning = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (JunoDiAudioProcessorEditor)
};
