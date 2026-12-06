#define TSF_IMPLEMENTATION
#include "tsf.h"
#include "SoundEngine.h"
#include <algorithm>
#include <cmath>

namespace
{
    int categoryForProgram (int p)
    {
        if (p < 4)   return kPiano;
        if (p < 24)  return kKeyOrgan;    // E.Piano, cravo, clav, percussao cromatica, orgaos
        if (p < 40)  return kGuitarBass;
        if (p < 52)  return kOrchestra;
        if (p < 55)  return kVocalPad;
        if (p < 56)  return kOrchestra;
        if (p < 64)  return kBrass;
        if (p < 80)  return kOrchestra;   // palhetas e flautas
        if (p < 88)  return kSynth;
        if (p < 96)  return kVocalPad;
        if (p < 104) return kSynth;
        if (p < 120) return kWorld;
        return kSynth;
    }
}

SoundEngine::SoundEngine() {}
SoundEngine::~SoundEngine() {}

SoundEngine::Bank::~Bank()
{
    for (auto& s : slots) if (s.f != nullptr) tsf_close (s.f);
    if (base != nullptr) tsf_close (base);
}

bool SoundEngine::load (const juce::File& file)
{
    juce::MemoryBlock mb;
    if (! file.existsAsFile() || ! file.loadFileAsData (mb)) return false;

    tsf* base = tsf_load_memory (mb.getData(), (int) mb.getSize());
    if (base == nullptr) return false;

    auto nb = std::make_shared<Bank>();
    nb->base = base;
    nb->name = file.getFileNameWithoutExtension();

    const int count = tsf_get_presetcount (base);
    for (int i = 0; i < count; ++i)
    {
        Tone t;
        t.presetIndex = i;
        t.bank = base->presets[i].bank;
        t.program = base->presets[i].preset;
        t.name = juce::String (tsf_get_presetname (base, i)).trim();
        t.category = (t.bank == 128) ? (int) kRhythm : categoryForProgram (t.program);
        nb->tones.push_back (t);
    }
    std::stable_sort (nb->tones.begin(), nb->tones.end(), [] (const Tone& a, const Tone& b)
    { return a.bank != b.bank ? a.bank < b.bank : a.program < b.program; });
    for (int i = 0; i < (int) nb->tones.size(); ++i)
        nb->cats[(size_t) nb->tones[(size_t) i].category].push_back (i);

    const int numSlots = 64;
    for (int i = 0; i < numSlots; ++i)
    {
        Slot s;
        s.f = tsf_copy (base);
        if (s.f == nullptr) break;
        tsf_set_max_voices (s.f, 16);
        tsf_set_output (s.f, TSF_STEREO_INTERLEAVED, (int) sr, 0.0f);
        nb->slots.push_back (s);
    }
    tsf_set_output (base, TSF_STEREO_INTERLEAVED, (int) sr, 0.0f);

    retired = bank;                 // o banco antigo so e destruido na proxima carga
    std::atomic_store (&bank, nb);
    loaded = true;
    return true;
}

juce::String SoundEngine::getFontName() const
{
    auto b = std::atomic_load (&bank);
    return b ? b->name : juce::String();
}

int SoundEngine::getNumTones() const
{
    auto b = std::atomic_load (&bank);
    return b ? (int) b->tones.size() : 0;
}

juce::String SoundEngine::getToneName (int i) const
{
    auto b = std::atomic_load (&bank);
    if (! b || i < 0 || i >= (int) b->tones.size()) return {};
    return b->tones[(size_t) i].name;
}

int SoundEngine::getToneCategory (int i) const
{
    auto b = std::atomic_load (&bank);
    if (! b || i < 0 || i >= (int) b->tones.size()) return -1;
    return b->tones[(size_t) i].category;
}

int SoundEngine::getToneProgram (int i) const
{
    auto b = std::atomic_load (&bank);
    if (! b || i < 0 || i >= (int) b->tones.size()) return -1;
    return b->tones[(size_t) i].program;
}

std::vector<int> SoundEngine::getCategoryList (int c) const
{
    auto b = std::atomic_load (&bank);
    if (! b || c < 0 || c >= kNumCategories) return {};
    return b->cats[(size_t) c];
}

int SoundEngine::findTone (int bankNum, int program) const
{
    auto b = std::atomic_load (&bank);
    if (! b) return -1;
    for (int i = 0; i < (int) b->tones.size(); ++i)
        if (b->tones[(size_t) i].bank == bankNum && b->tones[(size_t) i].program == program) return i;
    return -1;
}

void SoundEngine::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate;
    tmp.assign ((size_t) std::max (maxBlock, 2048) * 2, 0.f);
    if (auto b = std::atomic_load (&bank))
    {
        for (auto& s : b->slots) tsf_set_output (s.f, TSF_STEREO_INTERLEAVED, (int) sr, 0.0f);
        tsf_set_output (b->base, TSF_STEREO_INTERLEAVED, (int) sr, 0.0f);
    }
}

void SoundEngine::setPartTone (int part, int toneIndex)
{
    if (part >= 0 && part < 3) partTone[part] = toneIndex;
}

SoundEngine::Slot* SoundEngine::allocSlot (Bank& b)
{
    Slot* best = nullptr;
    for (auto& s : b.slots) if (s.state == 0) return &s;
    for (auto& s : b.slots) if (s.state == 2 && (best == nullptr || s.age < best->age)) best = &s;
    if (best == nullptr)
        for (auto& s : b.slots) if (best == nullptr || s.age < best->age) best = &s;
    if (best != nullptr) tsf_reset (best->f);
    return best;
}

void SoundEngine::noteOn (int part, int note, float velocity, float detuneSemis, float gain)
{
    auto b = std::atomic_load (&bank);
    if (! b || b->slots.empty()) return;
    const int toneIndex = partTone[juce::jlimit (0, 2, part)].load();
    if (toneIndex < 0 || toneIndex >= (int) b->tones.size()) return;

    Slot* s = allocSlot (*b);
    if (s == nullptr) return;
    s->note = note; s->state = 1; s->keyDown = true; s->sustained = false;
    s->drum = (part == 2); s->gain = gain; s->age = ++ageCounter;

    if (attackOff > 0) { s->env = 0.f; s->attackInc = 1.f / (float) (sr * 0.002 * std::pow (2.0, attackOff / 7.0)); }
    else               { s->env = 1.f; s->attackInc = 0.f; }
    s->relDec = 0.f;

    tsf_channel_set_presetindex (s->f, 0, b->tones[(size_t) toneIndex].presetIndex);
    tsf_channel_set_pitchrange (s->f, 0, 2.0f);
    tsf_channel_set_pitchwheel (s->f, 0, bend14);
    tsf_channel_set_tuning (s->f, 0, detuneSemis);
    tsf_channel_midi_control (s->f, 0, 1, mod7);
    tsf_channel_note_on (s->f, 0, note, juce::jlimit (0.01f, 1.0f, velocity));
}

void SoundEngine::releaseSlot (Slot& s)
{
    s.state = 2; s.keyDown = false; s.sustained = false;
    if (s.drum) return;                                   // bateria: one-shot, deixa terminar
    if (releaseOff == 0)
    {
        tsf_channel_note_off (s.f, 0, s.note);            // release natural do SoundFont
        s.relDec = 0.f;
    }
    else
    {
        const float sec = 0.06f * std::pow (2.0f, releaseOff / 9.5f);   // -64: ~0.5 ms ... +63: ~6 s
        s.relDec = 1.f / (float) (sr * sec);
        if (releaseOff < 0) tsf_channel_note_off (s.f, 0, s.note);      // encurta; positivo = sustenta ate o fade acabar
    }
}

void SoundEngine::freeSlot (Slot& s)
{
    tsf_reset (s.f);
    s.state = 0; s.note = -1; s.keyDown = false; s.sustained = false; s.env = 1.f; s.relDec = 0.f;
}

void SoundEngine::noteOff (int note, bool drums)
{
    auto b = std::atomic_load (&bank);
    if (! b || drums) return;
    for (auto& s : b->slots)
        if (s.state == 1 && s.keyDown && s.note == note && ! s.drum)
        {
            if (sustain) { s.keyDown = false; s.sustained = true; }
            else          releaseSlot (s);
        }
}

void SoundEngine::setSustain (bool on)
{
    sustain = on;
    if (on) return;
    if (auto b = std::atomic_load (&bank))
        for (auto& s : b->slots) if (s.state == 1 && s.sustained) releaseSlot (s);
}

void SoundEngine::setPitchBend (int v)
{
    bend14 = juce::jlimit (0, 16383, v);
    if (auto b = std::atomic_load (&bank))
        for (auto& s : b->slots) if (s.state != 0) tsf_channel_set_pitchwheel (s.f, 0, bend14);
}

void SoundEngine::setMod (int v)
{
    mod7 = juce::jlimit (0, 127, v);
    if (auto b = std::atomic_load (&bank))
        for (auto& s : b->slots) if (s.state != 0) tsf_channel_midi_control (s.f, 0, 1, mod7);
}

void SoundEngine::allNotesOff()
{
    sustain = false;
    if (auto b = std::atomic_load (&bank))
        for (auto& s : b->slots) if (s.state != 0) freeSlot (s);
}

void SoundEngine::render (float* left, float* right, int numSamples)
{
    auto b = std::atomic_load (&bank);
    if (! b) return;

    int done = 0;
    const int chunkMax = (int) (tmp.size() / 2);
    while (done < numSamples)
    {
        const int n = std::min (chunkMax, numSamples - done);
        for (auto& s : b->slots)
        {
            if (s.state == 0) continue;
            tsf_render_float (s.f, tmp.data(), n, 0);
            float* l = left + done;
            float* r = right + done;
            for (int i = 0; i < n; ++i)
            {
                if (s.attackInc > 0.f && s.env < 1.f) s.env = std::min (1.f, s.env + s.attackInc);
                if (s.state == 2 && s.relDec > 0.f)   s.env = std::max (0.f, s.env - s.relDec);
                const float g = s.env * s.gain;
                l[i] += tmp[(size_t) i * 2] * g;
                r[i] += tmp[(size_t) i * 2 + 1] * g;
            }
            if ((s.state == 2 && s.relDec > 0.f && s.env <= 0.f) || tsf_active_voice_count (s.f) == 0)
                freeSlot (s);
        }
        done += n;
    }
}
