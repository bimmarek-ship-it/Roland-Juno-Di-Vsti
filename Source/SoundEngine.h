#pragma once
#include <juce_core/juce_core.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <atomic>
#include <memory>
#include <vector>

struct tsf;

// Categorias dos botoes TONE do painel (0..8). O botao 9 (PERFORM) usa a lista de performances.
enum Category { kRhythm = 0, kPiano, kKeyOrgan, kGuitarBass, kOrchestra, kWorld, kBrass, kVocalPad, kSynth, kPerform, kNumCategories };

class SoundEngine
{
public:
    struct Tone { juce::String name; int presetIndex = 0; int bank = 0; int program = 0; int category = kSynth; };

    SoundEngine();
    ~SoundEngine();

    // ---- thread de mensagens ----
    bool load (const juce::File& sf2);
    bool isLoaded() const noexcept            { return loaded.load(); }
    juce::String getFontName() const;
    int  getNumTones() const;
    juce::String getToneName (int toneIndex) const;
    int  getToneCategory (int toneIndex) const;
    int  getToneProgram (int toneIndex) const;
    std::vector<int> getCategoryList (int category) const;
    int  findTone (int bank, int program) const;          // -1 se nao existir

    // ---- thread de audio ----
    void prepare (double sampleRate, int maxBlock);
    void setPartTone (int part, int toneIndex);           // part 0=upper 1=lower 2=drums
    void setEnvOffsets (int attackOffset, int releaseOffset) noexcept { attackOff = attackOffset; releaseOff = releaseOffset; }
    void noteOn (int part, int note, float velocity, float detuneSemis, float gain);
    void noteOff (int note, bool drums);
    void setSustain (bool on);
    void setPitchBend (int value14);
    void setMod (int value7);
    void allNotesOff();
    void render (float* left, float* right, int numSamples);

private:
    struct Slot
    {
        tsf* f = nullptr;
        int note = -1;
        int state = 0;               // 0 livre, 1 ativo, 2 em release
        float env = 1.f, attackInc = 0.f, relDec = 0.f, gain = 1.f;
        bool keyDown = false, sustained = false, drum = false;
        unsigned int age = 0;
    };

    struct Bank
    {
        tsf* base = nullptr;
        std::vector<Slot> slots;
        std::vector<Tone> tones;
        std::array<std::vector<int>, kNumCategories> cats;
        juce::String name;
        ~Bank();
    };

    Slot* allocSlot (Bank&);
    void  releaseSlot (Slot&);
    void  freeSlot (Slot&);

    std::shared_ptr<Bank> bank, retired;
    std::atomic<bool> loaded { false };
    std::atomic<int> partTone[3] { { 0 }, { 0 }, { 0 } };
    double sr = 44100.0;
    int attackOff = 0, releaseOff = 0, bend14 = 8192, mod7 = 0;
    bool sustain = false;
    unsigned int ageCounter = 0;
    std::vector<float> tmp;
};
