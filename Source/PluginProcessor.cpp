#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <algorithm>

using namespace juce;

namespace
{
    struct BoolDef { const char* id; const char* name; };
    const BoolDef kBools[] = {
        { "soloSynth", "Solo Synth" }, { "expression", "Expression" }, { "assignable", "Assignable" },
        { "midiController", "MIDI Controller" }, { "preview", "Preview" }, { "micReverb", "Mic In Reverb" },
        { "split", "Split" }, { "dual", "Dual" }, { "superLayer", "Super Layer" },
        { "arpeggio", "Arpeggio" }, { "chordMemory", "Chord Memory" }, { "vlink", "V-LINK" },
        { "transposeOn", "Transpose" }, { "numeric", "Numeric" }, { "favOn", "Favorite On/Off" },
        { "favBank", "Favorite Bank" }, { "write", "Write" }, { "shift", "Shift" }, { "exit", "Exit" },
        { "enter", "Enter" }, { "cUp", "Cursor Up" }, { "cDown", "Cursor Down" }, { "cLeft", "Cursor Left" },
        { "cRight", "Cursor Right" }, { "rhythmPattern", "Rhythm Pattern" }, { "centerCancel", "C.Cancel / Minus One" },
        { "songList", "Song List" }, { "rewind", "Rewind" }, { "forward", "Forward" }, { "level", "Level" },
        { "playStop", "Play/Stop" }, { "tapTempo", "Tap Tempo" } };
}

const std::vector<PerformanceDef>& JunoDiAudioProcessor::performances()
{
    static const std::vector<PerformanceDef> p = {
        { "Piano / Bass", 1, 0, 33 },      { "Piano & Strings", 2, 0, 48 },
        { "E.Piano / Bass", 1, 4, 32 },    { "Organ / Brass", 1, 18, 61 },
        { "Synth Lead + Pad", 2, 80, 89 }, { "Strings + Choir", 2, 48, 52 } };
    return p;
}

AudioProcessorValueTreeState::ParameterLayout JunoDiAudioProcessor::createLayout()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    auto pid = [] (const char* s) { return ParameterID { s, 1 }; };
    l.add (std::make_unique<AudioParameterFloat> (pid ("volume"), "Volume", NormalisableRange<float> (0.f, 1.f), 0.85f));
    l.add (std::make_unique<AudioParameterFloat> (pid ("micVolume"), "Mic In Volume", NormalisableRange<float> (0.f, 1.f), 0.f));
    l.add (std::make_unique<AudioParameterInt> (pid ("attack"), "Envelope Attack", -64, 63, 0));
    l.add (std::make_unique<AudioParameterInt> (pid ("release"), "Envelope Release", -64, 63, 0));
    l.add (std::make_unique<AudioParameterInt> (pid ("cutoff"), "Cutoff", -64, 63, 0));
    l.add (std::make_unique<AudioParameterInt> (pid ("resonance"), "Resonance", -64, 63, 0));
    l.add (std::make_unique<AudioParameterInt> (pid ("reverb"), "Reverb", 0, 127, 40));
    l.add (std::make_unique<AudioParameterInt> (pid ("transpose"), "Transpose Value", -5, 6, 0));
    l.add (std::make_unique<AudioParameterInt> (pid ("octave"), "Octave Shift", -3, 3, 0));
    l.add (std::make_unique<AudioParameterInt> (pid ("splitPoint"), "Split Point", 37, 96, 60));
    l.add (std::make_unique<AudioParameterInt> (pid ("arpStyle"), "Arpeggio Style", 0, 3, 0));
    l.add (std::make_unique<AudioParameterInt> (pid ("arpRate"), "Arpeggio Rate", 0, 2, 1));
    l.add (std::make_unique<AudioParameterInt> (pid ("chordForm"), "Chord Form", 0, 7, 0));
    l.add (std::make_unique<AudioParameterInt> (pid ("assignFn"), "D Beam Assignable", 0, 4, 0));
    for (auto& b : kBools)
        l.add (std::make_unique<AudioParameterBool> (pid (b.id), b.name, false));
    return l;
}

JunoDiAudioProcessor::JunoDiAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Mic In", AudioChannelSet::stereo(), false)
                          .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "JUNODI", createLayout())
{
    for (auto* p : getParameters())
        if (auto* r = dynamic_cast<RangedAudioParameter*> (p))
        {
            learnables.push_back (r);
            raw[r->paramID] = apvts.getRawParameterValue (r->paramID);
        }
    for (auto& c : ccMap) c = -1;
    auto bind = [this] (int cc, const char* id) { ccMap[(size_t) cc] = indexOfParam (id); };
    bind (7, "volume"); bind (71, "resonance"); bind (72, "release");
    bind (73, "attack"); bind (74, "cutoff");   bind (91, "reverb");
    resolveSf2OnStartup();
}

int JunoDiAudioProcessor::indexOfParam (const String& id) const
{
    for (size_t i = 0; i < learnables.size(); ++i) if (learnables[i]->paramID == id) return (int) i;
    return -1;
}

float JunoDiAudioProcessor::getParam (const String& id) const
{
    auto it = raw.find (id);
    return it != raw.end() ? it->second->load() : 0.f;
}

void JunoDiAudioProcessor::setParamValue (const String& id, float v)
{
    if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v));
}

// ------------------------------------------------------------------ tons
void JunoDiAudioProcessor::applyTone (int part, int idx)
{
    if (idx < 0) return;
    if (part == 0) toneUpper = idx; else toneLower = idx;
    engine.setPartTone (part, idx);
}

void JunoDiAudioProcessor::applyDefaultTones()
{
    category = kPiano;
    auto list = engine.getCategoryList (kPiano);
    const int up = list.empty() ? 0 : list.front();
    int low = engine.findTone (0, 33);
    if (low < 0) low = up;
    applyTone (0, up);
    applyTone (1, low);
    auto drums = engine.getCategoryList (kRhythm);
    if (! drums.empty()) engine.setPartTone (2, drums.front());
}

void JunoDiAudioProcessor::selectCategory (int c)
{
    if (c == kPerform) { selectPerformance (performanceIdx); return; }
    category = c;
    auto list = engine.getCategoryList (c);
    if (! list.empty()) applyTone (focusPart, list.front());
}

void JunoDiAudioProcessor::stepTone (int d)
{
    if (category == kPerform) { stepPerformance (d); return; }
    auto list = engine.getCategoryList (category);
    if (list.empty()) return;
    const int cur = (focusPart == 0) ? toneUpper.load() : toneLower.load();
    int pos = 0;
    for (size_t i = 0; i < list.size(); ++i) if (list[i] == cur) pos = (int) i;
    const int n = (int) list.size();
    pos = ((pos + d) % n + n) % n;
    applyTone (focusPart, list[(size_t) pos]);
}

void JunoDiAudioProcessor::selectPerformance (int idx)
{
    const auto& p = performances();
    idx = jlimit (0, (int) p.size() - 1, idx);
    performanceIdx = idx;
    category = kPerform;
    const auto& d = p[(size_t) idx];
    applyTone (0, engine.findTone (0, d.upperProg));
    if (d.mode != 0) applyTone (1, engine.findTone (0, d.lowerProg));
    setParamValue ("split", d.mode == 1 ? 1.f : 0.f);
    setParamValue ("dual",  d.mode == 2 ? 1.f : 0.f);
}

void JunoDiAudioProcessor::stepPerformance (int d)
{
    const int n = (int) performances().size();
    selectPerformance (((performanceIdx + d) % n + n) % n);
}

void JunoDiAudioProcessor::octaveStep (int d)
{
    if (d == 0) setParamValue ("octave", 0.f);
    else setParamValue ("octave", (float) jlimit (-3, 3, (int) getParam ("octave") + d));
}

void JunoDiAudioProcessor::transposeStep (int d)
{
    setParamValue ("transpose", (float) jlimit (-5, 6, (int) getParam ("transpose") + d));
    setParamValue ("transposeOn", 1.f);
}

StringArray JunoDiAudioProcessor::getDisplayLines() const
{
    StringArray s;
    if (! engine.isLoaded())
    {
        s.add ("JunoDi VST"); s.add ("No SoundFont loaded"); s.add ("MENU > Load SoundFont");
        return s;
    }
    auto cut = [] (String t) { return t.substring (0, 22); };
    const int up = toneUpper.load(), low = toneLower.load();
    if (category == kPerform)
        s.add (cut (String::formatted ("P%02d:%s", performanceIdx.load() + 1, performances()[(size_t) performanceIdx.load()].name)));
    else
        s.add (cut (String::formatted ("%03d:%s", up + 1, engine.getToneName (up).toRawUTF8())));
    const bool two = getParam ("split") > 0.5f || getParam ("dual") > 0.5f;
    s.add (cut (String (focusPart == 0 && two ? ">" : " ") + "U " + engine.getToneName (up)));
    s.add (two ? cut (String (focusPart == 1 ? ">" : " ") + "L " + engine.getToneName (low)) : String());
    return s;
}

// ------------------------------------------------------------------ soundfont
void JunoDiAudioProcessor::resolveSf2OnStartup()
{
    const File candidates[] = {
        File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("JunoDiVST/JunoDi.sf2"),
        File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("JunoDiVST/JunoDi.sf2"),
        File::getSpecialLocation (File::currentExecutableFile).getSiblingFile ("JunoDi.sf2") };
    for (auto& f : candidates)
        if (f.existsAsFile()) { loadSoundFont (f); return; }
}

void JunoDiAudioProcessor::loadSoundFont (const File& f)
{
    if (engine.load (f))
    {
        pendingSf2Path = f.getFullPathName();
        applyDefaultTones();
    }
}

// ------------------------------------------------------------------ MIDI learn
void JunoDiAudioProcessor::clearLearn (const String& id)
{
    const int idx = indexOfParam (id);
    for (auto& c : ccMap) if (c.load() == idx) c = -1;
}

void JunoDiAudioProcessor::clearAllLearn() { for (auto& c : ccMap) c = -1; }

String JunoDiAudioProcessor::getAssignmentText (const String& id) const
{
    const int idx = indexOfParam (id);
    if (idx >= 0 && learnIndex.load() == idx) return "aguardando CC...";
    for (size_t cc = 0; cc < 128; ++cc) if (ccMap[cc].load() == idx) return "CC " + String ((int) cc);
    return "sem atribuicao";
}

StringArray JunoDiAudioProcessor::getAllAssignments() const
{
    StringArray a;
    for (size_t cc = 0; cc < 128; ++cc)
    {
        const int idx = ccMap[cc].load();
        if (idx >= 0) a.add ("CC " + String ((int) cc) + "  ->  " + learnables[(size_t) idx]->getName (64));
    }
    return a;
}

// ------------------------------------------------------------------ audio
bool JunoDiAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    if (l.getMainOutputChannelSet() != AudioChannelSet::stereo()) return false;
    const auto in = l.getMainInputChannelSet();
    return in.isDisabled() || in == AudioChannelSet::stereo() || in == AudioChannelSet::mono();
}

void JunoDiAudioProcessor::prepareToPlay (double sr, int bs)
{
    sampleRateHz = sr; blockSize = bs;
    engine.prepare (sr, bs);
    uiMidi.reset (sr);
    micBuf.setSize (2, bs);
    reverb.setSampleRate (sr); micReverb.setSampleRate (sr);
    dsp::ProcessSpec spec { sr, (uint32) bs, 1 };
    for (auto* f : { &filterL, &filterR }) { f->prepare (spec); f->setType (dsp::StateVariableTPTFilterType::lowpass); f->reset(); }
    exprGain.reset (sr, 0.02);
    exprGain.setCurrentAndTargetValue (1.f);
}

std::vector<int> JunoDiAudioProcessor::expandKey (int key) const
{
    static const std::vector<std::vector<int>> forms = {
        { 0, 4, 7 }, { 0, 3, 7 }, { 0, 4, 7, 10 }, { 0, 4, 7, 11 }, { 0, 3, 7, 10 }, { 0, 7, 12 }, { 0, 5, 7 }, { 0, 12 } };
    const int base = key + (transposeOn ? transposeVal : 0) + 12 * octaveVal;
    std::vector<int> r;
    if (chordOn) for (int i : forms[(size_t) jlimit (0, 7, chordForm)]) r.push_back (base + i);
    else r.push_back (base);
    r.erase (std::remove_if (r.begin(), r.end(), [] (int n) { return n < 0 || n > 127; }), r.end());
    return r;
}

void JunoDiAudioProcessor::readControls()
{
    auto b = [this] (const char* id) { return getParam (id) > 0.5f; };
    auto i = [this] (const char* id) { return (int) std::lround (getParam (id)); };

    splitOn = b ("split"); dualOn = b ("dual"); superOn = b ("superLayer");
    arpOn = b ("arpeggio"); chordOn = b ("chordMemory"); transposeOn = b ("transposeOn");
    rhythmOn = b ("rhythmPattern"); playOn = b ("playStop");
    attackOff = i ("attack"); releaseOff = i ("release"); cutOff = i ("cutoff"); resOff = i ("resonance");
    reverbAmt = i ("reverb"); transposeVal = i ("transpose"); octaveVal = i ("octave");
    splitPoint = i ("splitPoint"); arpStyle = i ("arpStyle"); arpRate = i ("arpRate");
    chordForm = i ("chordForm"); assignFn = i ("assignFn");

    if (splitOn && ! prevSplit && dualOn)  { setParamValue ("dual", 0.f);  dualOn = false; }
    if (dualOn  && ! prevDual  && splitOn) { setParamValue ("split", 0.f); splitOn = false; }
    prevSplit = splitOn; prevDual = dualOn;

    if (! arpOn && prevArp)
    {
        for (int k : arpSounding) engine.noteOff (k, false);
        arpSounding.clear(); heldKeys.clear();
    }
    prevArp = arpOn;

    const bool tap = b ("tapTempo");
    if (tap && ! prevTap)
    {
        const auto now = Time::currentTimeMillis();
        const auto dt = now - lastTapMs;
        if (dt > 200 && dt < 2000) tempoBpm = (float) (60000.0 / (double) dt);
        lastTapMs = now;
    }
    prevTap = tap;

    const bool up = b ("cUp"), down = b ("cDown");
    if ((up && ! prevUp) || (down && ! prevDown)) toggleFocus();
    prevUp = up; prevDown = down;
}

void JunoDiAudioProcessor::handleController (int cc, int value)
{
    const int idx = ccMap[(size_t) cc].load();
    if (idx < 0 || idx >= (int) learnables.size()) return;
    learnables[(size_t) idx]->setValueNotifyingHost ((float) value / 127.0f);
}

void JunoDiAudioProcessor::handleIncoming (const MidiMessage& m, int pos, MidiBuffer& out)
{
    if (m.isNoteOn())
    {
        const int key = m.getNoteNumber();
        lastVel = m.getVelocity();
        if (splitLearn.exchange (false)) { setParamValue ("splitPoint", (float) jlimit (37, 96, key)); return; }
        if (arpOn)
        {
            if (std::find (heldKeys.begin(), heldKeys.end(), key) == heldKeys.end()) heldKeys.push_back (key);
            return;
        }
        auto notes = expandKey (key);
        activeMap[(size_t) key] = notes;
        for (int n : notes) out.addEvent (MidiMessage::noteOn (1, n, (uint8) lastVel), pos);
    }
    else if (m.isNoteOff())
    {
        const int key = m.getNoteNumber();
        heldKeys.erase (std::remove (heldKeys.begin(), heldKeys.end(), key), heldKeys.end());
        for (int n : activeMap[(size_t) key]) out.addEvent (MidiMessage::noteOff (1, n), pos);
        activeMap[(size_t) key].clear();
    }
    else if (m.isController())
    {
        const int cc = m.getControllerNumber(), v = m.getControllerValue();
        if (learnIndex.load() >= 0)
        {
            const int idx = learnIndex.exchange (-1);
            for (auto& c : ccMap) if (c.load() == idx) c = -1;
            ccMap[(size_t) cc] = idx;
            return;
        }
        if (ccMap[(size_t) cc].load() >= 0) { handleController (cc, v); return; }
        if (cc == 11) { exprCC = (float) v / 127.f; return; }
        if (cc == 1 || cc == 64 || cc == 120 || cc == 123) out.addEvent (m, pos);
    }
    else if (m.isPitchWheel())
        out.addEvent (m, pos);
    else if (m.isProgramChange())
    {
        const int t = engine.findTone (0, m.getProgramChangeNumber());
        if (t >= 0) applyTone (focusPart, t);
    }
    else if (m.isAllNotesOff() || m.isAllSoundOff())
        out.addEvent (m, pos);
}

void JunoDiAudioProcessor::generateInternal (int n, MidiBuffer& out)
{
    float bpm = tempoBpm.load();
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto hb = pos->getBpm()) bpm = (float) *hb;
    bpm = jlimit (30.f, 300.f, bpm);

    if (arpOn)
    {
        const double stepsPerBeat = arpRate == 0 ? 2.0 : (arpRate == 1 ? 4.0 : 8.0);
        const double stepLen = sampleRateHz * 60.0 / ((double) bpm * stepsPerBeat);
        while (arpCountdown < (double) n)
        {
            const int pos = (int) arpCountdown;
            for (int k : arpSounding) out.addEvent (MidiMessage::noteOff (1, k), pos);
            arpSounding.clear();
            if (! heldKeys.empty())
            {
                auto seq = heldKeys;
                std::sort (seq.begin(), seq.end());
                const int sz = (int) seq.size();
                int idx = 0;
                switch (arpStyle)
                {
                    case 0:  idx = arpIdx % sz; break;
                    case 1:  idx = sz - 1 - (arpIdx % sz); break;
                    case 2:  { const int period = std::max (1, 2 * sz - 2); const int i = arpIdx % period; idx = i < sz ? i : period - i; break; }
                    default: idx = rnd.nextInt (sz); break;
                }
                ++arpIdx;
                for (int k : expandKey (seq[(size_t) idx]))
                {
                    out.addEvent (MidiMessage::noteOn (1, k, (uint8) lastVel), pos);
                    arpSounding.push_back (k);
                }
            }
            arpCountdown += stepLen;
        }
        arpCountdown -= (double) n;
    }
    else { arpCountdown = 0.0; arpIdx = 0; }

    if (rhythmOn && playOn)
    {
        const double stepLen = sampleRateHz * 60.0 / ((double) bpm * 4.0);
        static const int kick[16]  = { 1,0,0,0, 0,0,0,0, 1,0,1,0, 0,0,0,0 };
        static const int snare[16] = { 0,0,0,0, 1,0,0,0, 0,0,0,0, 1,0,0,0 };
        while (patternCountdown < (double) n)
        {
            const int pos = (int) patternCountdown, s = patternStep % 16;
            if (kick[s])  out.addEvent (MidiMessage::noteOn (10, 36, (uint8) 110), pos);
            if (snare[s]) out.addEvent (MidiMessage::noteOn (10, 38, (uint8) 105), pos);
            if (s % 2 == 0) out.addEvent (MidiMessage::noteOn (10, 42, (uint8) (s % 4 == 0 ? 90 : 70)), pos);
            ++patternStep;
            patternCountdown += stepLen;
        }
        patternCountdown -= (double) n;
    }
    else { patternCountdown = 0.0; patternStep = 0; }
}

void JunoDiAudioProcessor::applyEngineEvent (const MidiMessage& m)
{
    if (m.isNoteOn())
    {
        const int note = m.getNoteNumber();
        const float v = m.getFloatVelocity();
        if (m.getChannel() == 10) { engine.noteOn (2, note, v, 0.f, 0.9f); return; }
        if (dualOn)       { engine.noteOn (0, note, v, 0.f, 0.75f); engine.noteOn (1, note, v, 0.f, 0.75f); }
        else if (splitOn) { engine.noteOn (note < splitPoint ? 1 : 0, note, v, 0.f, 0.9f); }
        else if (superOn) { engine.noteOn (0, note, v, 0.f, 0.55f); engine.noteOn (0, note, v, 0.14f, 0.45f); engine.noteOn (0, note, v, -0.14f, 0.45f); }
        else              { engine.noteOn (0, note, v, 0.f, 0.9f); }
    }
    else if (m.isNoteOff())      engine.noteOff (m.getNoteNumber(), m.getChannel() == 10);
    else if (m.isPitchWheel())   engine.setPitchBend (m.getPitchWheelValue());
    else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
    else if (m.isController())
    {
        if (m.getControllerNumber() == 1)  engine.setMod (m.getControllerValue());
        if (m.getControllerNumber() == 64) engine.setSustain (m.getControllerValue() >= 64);
    }
}

void JunoDiAudioProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();

    const bool micEnabled = getBusCount (true) > 0 && getBus (true, 0)->isEnabled();
    if (micEnabled)
    {
        if (micBuf.getNumSamples() < n) micBuf.setSize (2, n, false, false, true);
        auto in = getBusBuffer (buffer, true, 0);
        micBuf.copyFrom (0, 0, in, 0, 0, n);
        micBuf.copyFrom (1, 0, in, in.getNumChannels() > 1 ? 1 : 0, 0, n);
    }
    auto out = getBusBuffer (buffer, false, 0);
    out.clear();

    keyboardState.processNextMidiBuffer (midi, 0, n, true);
    uiMidi.removeNextBlockOfMessages (midi, n);
    readControls();

    // ---- D Beam ----
    const bool beam = dBeamActive.load();
    const float bv = dBeamValue.load();
    int cutEff = cutOff, resEff = resOff, revEff = reverbAmt;
    MidiBuffer ev;
    if (getParam ("soloSynth") > 0.5f && beam)
    {
        const int note = 36 + (int) (bv * 48.f);
        if (note != soloNote)
        {
            if (soloNote >= 0) ev.addEvent (MidiMessage::noteOff (1, soloNote), 0);
            ev.addEvent (MidiMessage::noteOn (1, note, (uint8) 100), 0);
            soloNote = note;
        }
    }
    else if (soloNote >= 0) { ev.addEvent (MidiMessage::noteOff (1, soloNote), 0); soloNote = -1; }

    if (getParam ("assignable") > 0.5f)
    {
        if (beam)
            switch (assignFn)
            {
                case 0: engine.setMod ((int) (bv * 127.f)); break;
                case 1: cutEff = jlimit (-64, 63, cutOff + (int) (bv * 63.f)); break;
                case 2: resEff = jlimit (-64, 63, resOff + (int) (bv * 63.f)); break;
                case 3: revEff = jmax (reverbAmt, (int) (bv * 127.f)); break;
                default: engine.setPitchBend (8192 + (int) (bv * 8191.f)); break;
            }
        else if (prevBeam) { engine.setMod (0); engine.setPitchBend (8192); }
    }
    prevBeam = beam;
    exprGain.setTargetValue ((getParam ("expression") > 0.5f && beam) ? bv : exprCC);

    for (const auto meta : midi) handleIncoming (meta.getMessage(), meta.samplePosition, ev);
    if (getParam ("preview") > 0.5f && ! prevPreview) ev.addEvent (MidiMessage::noteOn (1, 60, (uint8) 100), 0);
    if (getParam ("preview") < 0.5f && prevPreview)   ev.addEvent (MidiMessage::noteOff (1, 60), 0);
    prevPreview = getParam ("preview") > 0.5f;
    generateInternal (n, ev);

    // ---- sintese ----
    float* L = out.getWritePointer (0);
    float* R = out.getNumChannels() > 1 ? out.getWritePointer (1) : L;
    engine.setEnvOffsets (attackOff, releaseOff);
    int pos = 0;
    for (const auto meta : ev)
    {
        const int p = jlimit (0, n, meta.samplePosition);
        if (p > pos) { engine.render (L + pos, R + pos, p - pos); pos = p; }
        applyEngineEvent (meta.getMessage());
    }
    if (pos < n) engine.render (L + pos, R + pos, n - pos);

    // ---- filtro CUTOFF / RESONANCE ----
    bool useFilter = false;
    float f = 20000.f, q = 0.707f;
    if (cutEff < 0) { f = 20000.f * std::pow (2.f, (float) cutEff / 8.f); useFilter = true; }
    if (resEff > 0)
    {
        if (cutEff >= 0) f = jmin (19000.f, 8000.f * std::pow (2.f, (float) cutEff / 9.f));
        q = 0.707f + (float) resEff * 0.2f;
        useFilter = true;
    }
    if (useFilter)
    {
        for (auto* fl : { &filterL, &filterR }) { fl->setCutoffFrequency (f); fl->setResonance (q); }
        for (int i = 0; i < n; ++i) { L[i] = filterL.processSample (0, L[i]); if (R != L) R[i] = filterR.processSample (0, R[i]); }
    }

    // ---- reverb (REVERB do SOUND MODIFY) ----
    Reverb::Parameters rp;
    rp.roomSize = 0.7f; rp.damping = 0.5f; rp.width = 1.f; rp.freezeMode = 0.f;
    rp.wetLevel = (float) revEff / 127.f * 0.45f; rp.dryLevel = 1.f - rp.wetLevel * 0.5f;
    reverb.setParameters (rp);
    if (R != L) reverb.processStereo (L, R, n); else reverb.processMono (L, n);

    // ---- MIC IN ----
    if (micEnabled)
    {
        const float mv = getParam ("micVolume");
        if (mv > 0.001f)
        {
            micBuf.applyGain (0, n, mv * mv);
            if (getParam ("micReverb") > 0.5f)
            {
                Reverb::Parameters mp; mp.roomSize = 0.6f; mp.damping = 0.4f; mp.wetLevel = 0.35f; mp.dryLevel = 0.7f; mp.width = 1.f;
                micReverb.setParameters (mp);
                micReverb.processStereo (micBuf.getWritePointer (0), micBuf.getWritePointer (1), n);
            }
            for (int i = 0; i < n; ++i) { L[i] += micBuf.getSample (0, i); if (R != L) R[i] += micBuf.getSample (1, i); }
        }
    }

    // ---- volume mestre + expression ----
    const float vol = getParam ("volume");
    const float master = vol < 0.001f ? 0.f : Decibels::decibelsToGain (-60.f + 60.f * vol);
    for (int i = 0; i < n; ++i)
    {
        const float g = master * exprGain.getNextValue();
        L[i] *= g; if (R != L) R[i] *= g;
    }
}

// ------------------------------------------------------------------ estado
void JunoDiAudioProcessor::getStateInformation (MemoryBlock& dest)
{
    auto st = apvts.copyState();
    st.setProperty ("sf2Path", pendingSf2Path, nullptr);
    st.setProperty ("category", category.load(), nullptr);
    st.setProperty ("toneUpper", toneUpper.load(), nullptr);
    st.setProperty ("toneLower", toneLower.load(), nullptr);
    st.setProperty ("perfIdx", performanceIdx.load(), nullptr);
    String map;
    for (size_t cc = 0; cc < 128; ++cc)
    {
        const int idx = ccMap[cc].load();
        if (idx >= 0) map << (int) cc << ":" << learnables[(size_t) idx]->paramID << ";";
    }
    st.setProperty ("ccMap", map, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}

void JunoDiAudioProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr) return;
    auto st = ValueTree::fromXml (*xml);
    if (! st.isValid()) return;
    apvts.replaceState (st);

    for (auto& c : ccMap) c = -1;
    for (auto& item : StringArray::fromTokens (st.getProperty ("ccMap").toString(), ";", ""))
    {
        const int colon = item.indexOfChar (':');
        if (colon < 0) continue;
        const int cc = item.substring (0, colon).getIntValue();
        const int idx = indexOfParam (item.substring (colon + 1));
        if (cc >= 0 && cc < 128 && idx >= 0) ccMap[(size_t) cc] = idx;
    }

    const String path = st.getProperty ("sf2Path").toString();
    if (path.isNotEmpty() && File (path).existsAsFile() && File (path).getFullPathName() != pendingSf2Path)
        loadSoundFont (File (path));

    if (engine.isLoaded())
    {
        const int n = engine.getNumTones();
        const int up = (int) st.getProperty ("toneUpper", -1), low = (int) st.getProperty ("toneLower", -1);
        if (up >= 0 && up < n) applyTone (0, up);
        if (low >= 0 && low < n) applyTone (1, low);
        category = (int) st.getProperty ("category", (int) kPiano);
        performanceIdx = (int) st.getProperty ("perfIdx", 0);
    }
}

AudioProcessorEditor* JunoDiAudioProcessor::createEditor() { return new JunoDiAudioProcessorEditor (*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new JunoDiAudioProcessor(); }
