#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <map>
#include "SoundEngine.h"

struct PerformanceDef { const char* name; int mode; int upperProg; int lowerProg; };   // mode: 0 normal, 1 split, 2 dual

class JunoDiAudioProcessor : public juce::AudioProcessor
{
public:
    JunoDiAudioProcessor();
    ~JunoDiAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "JunoDi VST"; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- API da interface ----
    float getParam (const juce::String& id) const;
    void  setParamValue (const juce::String& id, float realValue);
    void  selectCategory (int category);
    void  stepTone (int delta);
    void  selectPerformance (int index);
    void  stepPerformance (int delta);
    void  toggleFocus() { focusPart = 1 - focusPart.load(); }
    void  octaveStep (int d);
    void  transposeStep (int d);
    void  loadSoundFont (const juce::File& f);
    void  setDBeam (bool active, float value) { dBeamActive = active; dBeamValue = value; }
    juce::StringArray getDisplayLines() const;

    // MIDI learn
    void beginLearn (const juce::String& paramID) { learnIndex = indexOfParam (paramID); }
    void cancelLearn() { learnIndex = -1; }
    bool anyLearning() const { return learnIndex.load() >= 0; }
    bool isLearning (const juce::String& paramID) const { return learnIndex.load() >= 0 && learnIndex.load() == indexOfParam (paramID); }
    void clearLearn (const juce::String& paramID);
    void clearAllLearn();
    juce::String getAssignmentText (const juce::String& paramID) const;
    juce::StringArray getAllAssignments() const;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static const std::vector<PerformanceDef>& performances();

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;
    juce::MidiMessageCollector uiMidi;
    SoundEngine engine;

    std::atomic<int> category { kPiano }, toneUpper { -1 }, toneLower { -1 }, focusPart { 0 }, performanceIdx { 0 };
    std::atomic<bool> splitLearn { false };
    std::atomic<float> dBeamValue { 0.f };
    std::atomic<bool> dBeamActive { false };
    std::atomic<float> tempoBpm { 120.f };

private:
    int indexOfParam (const juce::String& id) const;
    void applyTone (int part, int toneIndex);
    void applyDefaultTones();
    void readControls();
    void handleIncoming (const juce::MidiMessage&, int pos, juce::MidiBuffer& out);
    void generateInternal (int numSamples, juce::MidiBuffer& out);
    void applyEngineEvent (const juce::MidiMessage&);
    std::vector<int> expandKey (int key) const;
    void handleController (int cc, int value);
    void resolveSf2OnStartup();

    std::vector<juce::RangedAudioParameter*> learnables;
    std::array<std::atomic<int>, 128> ccMap;
    std::atomic<int> learnIndex { -1 };
    std::map<juce::String, std::atomic<float>*> raw;

    juce::AudioBuffer<float> micBuf;
    juce::Reverb reverb, micReverb;
    juce::dsp::StateVariableTPTFilter<float> filterL, filterR;
    juce::SmoothedValue<float> exprGain { 1.f };
    double sampleRateHz = 44100.0;
    int blockSize = 512;

    // estado de controles (audio thread)
    bool splitOn = false, dualOn = false, superOn = false, arpOn = false, chordOn = false, transposeOn = false;
    bool rhythmOn = false, playOn = false, prevTap = false, prevPreview = false, prevUp = false, prevDown = false;
    bool prevSplit = false, prevDual = false, prevArp = false, prevBeam = false;
    int attackOff = 0, releaseOff = 0, cutOff = 0, resOff = 0, reverbAmt = 40, transposeVal = 0, octaveVal = 0;
    int splitPoint = 60, arpStyle = 0, arpRate = 1, chordForm = 0, assignFn = 0;
    float exprCC = 1.f;
    int soloNote = -1;
    juce::int64 lastTapMs = 0;
    juce::Random rnd;

    std::array<std::vector<int>, 128> activeMap;
    std::vector<int> heldKeys, arpSounding;
    double arpCountdown = 0.0, patternCountdown = 0.0;
    int arpIdx = 0, patternStep = 0, lastVel = 100;

    juce::String pendingSf2Path;
    std::unique_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (JunoDiAudioProcessor)
};
