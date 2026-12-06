# Referência extraída dos manuais enviados

## CCs (MIDI Implementation, JUNO-Di v1.00)
| CC | Função | No plugin |
|---|---|---|
| 1 | Modulation | engine (vibrato do SF2) |
| 7 | Volume | knob VOLUME |
| 11 | Expression | ganho |
| 64 | Hold 1 | sustain |
| 71 | Resonance (relativo, 64=0) | knob RESONANCE |
| 72 | Release | knob RELEASE |
| 73 | Attack | knob ATTACK |
| 74 | Cutoff | knob CUTOFF |
| 91 | Reverb send | knob REVERB |
| 120/123 | All sound/notes off | sim |
Pitch bend ±2 semitons; Program Change seleciona o timbre GM (banco 0) na parte em foco.

## Waveform List (JUNO-Di_PA.pdf)
850 ondas PCM (001 Ult.P*mp A L … 850 TB Dst Saw C): pianos, EPs, clavs, órgãos, guitarras, baixos, sopros,
cordas, pads, vozes, sinos, ondas de sintetizador, ruídos, efeitos, kits de bateria. O plugin lê timbres de um SoundFont;
essas ondas só podem ser usadas se você fornecer um `.sf2` que as contenha.
