#pragma once
// Layout do painel frontal do JUNO-Di em coordenadas de referencia (2860 x 830).
// Todas as posicoes foram medidas sobre as ilustracoes do painel no manual do proprietario (pag. 14-15).
namespace panel
{
    constexpr float W = 2860.f, H = 830.f;

    struct KnobDef { const char* id; const char* label; float x, y, r; };
    inline const KnobDef knobs[] = {
        { "volume",    "",           565.f,  278.f, 26.f },
        { "micVolume", "VOLUME",     683.f,  278.f, 28.f },
        { "attack",    "ATTACK",     2205.f, 202.f, 32.f },
        { "release",   "RELEASE",    2287.f, 202.f, 32.f },
        { "reverb",    "REVERB",     2365.f, 202.f, 32.f },
        { "cutoff",    "CUTOFF",     2205.f, 294.f, 32.f },
        { "resonance", "RESONANCE",  2287.f, 294.f, 32.f } };

    enum Kind { Toggle, Momentary, Action };
    struct BtnDef { const char* id; const char* label; float x, y, w, h; Kind kind; bool param; };

    inline const BtnDef buttons[] = {
        // D BEAM
        { "soloSynth",   "SOLO\nSYNTH",        420.f, 266.f, 34.f, 24.f, Toggle,    true },
        { "expression",  "EXPRESSION",         465.f, 266.f, 34.f, 24.f, Toggle,    true },
        { "assignable",  "ASSIGNABLE",         441.f, 307.f, 34.f, 24.f, Toggle,    true },
        // MODE / MIC
        { "menu",        "MENU",               671.f, 174.f, 34.f, 24.f, Action,    false },
        { "midiController","MIDI\nCONTROLLER", 715.f, 174.f, 34.f, 24.f, Toggle,    true },
        { "preview",     "PREVIEW",            759.f, 174.f, 34.f, 24.f, Momentary, true },
        { "micReverb",   "REVERB",             759.f, 274.f, 34.f, 24.f, Toggle,    true },
        // KEYBOARD
        { "split",       "SPLIT",              847.f, 175.f, 34.f, 24.f, Toggle,    true },
        { "dual",        "DUAL",               890.f, 175.f, 34.f, 24.f, Toggle,    true },
        { "superLayer",  "SUPER\nLAYER",       934.f, 175.f, 34.f, 24.f, Toggle,    true },
        { "arpeggio",    "ARPEGGIO",           847.f, 229.f, 34.f, 24.f, Toggle,    true },
        { "chordMemory", "CHORD\nMEMORY",      890.f, 229.f, 34.f, 24.f, Toggle,    true },
        { "vlink",       "V-LINK",             934.f, 229.f, 34.f, 24.f, Toggle,    true },
        { "transposeBtn","TRANS-\nPOSE",       847.f, 285.f, 34.f, 24.f, Action,    false },
        { "octDown",     "DOWN",               890.f, 285.f, 34.f, 24.f, Action,    false },
        { "octUp",       "UP",                 934.f, 285.f, 34.f, 24.f, Action,    false },
        // NUMERIC / FAVORITE
        { "numeric",     "NUMERIC",            1049.f, 228.f, 34.f, 24.f, Toggle,   true },
        { "favOn",       "ON/OFF",             1028.f, 285.f, 30.f, 24.f, Toggle,   true },
        { "favBank",     "BANK",               1071.f, 285.f, 30.f, 24.f, Toggle,   true },
        // WRITE / cursores / SHIFT EXIT ENTER
        { "write",       "WRITE",              1908.f, 145.f, 40.f, 20.f, Momentary, true },
        { "cUp",         "",                   1861.f, 185.f, 32.f, 22.f, Momentary, true },
        { "cLeft",       "",                   1813.f, 211.f, 32.f, 22.f, Momentary, true },
        { "cRight",      "",                   1909.f, 211.f, 32.f, 22.f, Momentary, true },
        { "cDown",       "",                   1861.f, 238.f, 32.f, 22.f, Momentary, true },
        { "shift",       "SHIFT",              1813.f, 300.f, 32.f, 22.f, Momentary, true },
        { "exit",        "EXIT",               1861.f, 300.f, 32.f, 22.f, Momentary, true },
        { "enter",       "ENTER",              1909.f, 300.f, 32.f, 22.f, Momentary, true },
        // SONG PLAYER
        { "rhythmPattern","RHYTHM\nPATTERN",   2004.f, 182.f, 32.f, 22.f, Toggle,   true },
        { "centerCancel","C. CANCEL\nMINUS ONE",2051.f,182.f, 32.f, 22.f, Toggle,   true },
        { "songList",    "SONG\nLIST",         2100.f, 182.f, 32.f, 22.f, Momentary, true },
        { "rewind",      "<</|<",              2004.f, 241.f, 32.f, 22.f, Momentary, true },
        { "forward",     ">|/>>",              2051.f, 241.f, 32.f, 22.f, Momentary, true },
        { "level",       "LEVEL",              2100.f, 241.f, 32.f, 22.f, Toggle,   true },
        { "playStop",    "PLAY/STOP",          2016.f, 307.f, 42.f, 34.f, Toggle,   true },
        { "tapTempo",    "TAP TEMPO",          2088.f, 307.f, 52.f, 34.f, Momentary, true } };

    inline const char* toneNames[10] = { "RHYTHM", "PIANO", "KEYBOARD/\nORGAN", "GUITAR/\nBASS", "ORCHESTRA",
                                         "WORLD", "BRASS", "VOCAL/\nPAD", "SYNTH", "PERFORM" };
    constexpr float toneX0 = 1160.f, toneDX = 62.5f, toneY = 290.f, toneW = 46.f, toneH = 34.f;

    // areas dos componentes especiais
    struct Rect { float x, y, w, h; };
    constexpr Rect lcd   { 1228.f, 104.f, 338.f, 104.f };
    constexpr Rect dial  { 1590.f, 100.f, 124.f, 124.f };
    constexpr Rect beam  { 400.f, 112.f, 90.f, 44.f };
    constexpr Rect lever { 100.f, 440.f, 230.f, 200.f };
    constexpr Rect keys  { 369.f, 410.f, 2376.f, 400.f };
}
