# JunoDi VST

Instrumento **VST3 (Windows x64)** + Standalone com o painel frontal do Roland JUNO-Di recriado em vetor
(mesmas posições de knobs, botões, display, dial e teclado de 61 teclas, medidas sobre as figuras do manual).
Motor de som: **SoundFont (.sf2)** via TinySoundFont. Interface: JUCE 7.
<img width="1438" height="449" alt="Juno Di" src="https://github.com/user-attachments/assets/a6d87e0c-eec2-446e-ae8b-574168c81212" />


## O que funciona

| Controle | Função |
|---|---|
| VOLUME | volume mestre |
| ENVELOPE ATTACK / RELEASE | offsets -64..+63 (0 = natural do SoundFont). Attack só alonga; Release encurta (<0) ou sustenta (>0) |
| CUTOFF / RESONANCE | filtro passa-baixa ressonante (offsets -64..+63) |
| REVERB | quantidade de reverb |
| MIC IN VOLUME / REVERB | entrada de microfone (bus de entrada opcional do host) com reverb próprio |
| Dial + botões TONE (RHYTHM…SYNTH) | navega nos timbres do SoundFont por categoria GM; PERFORM = 6 performances de exemplo |
| SPLIT / DUAL / SUPER LAYER | split (ponto no menu ou "definir tocando uma tecla"), camada dupla, 3 vozes com detune |
| ARPEGGIO / CHORD MEMORY | arpejador (up/down/up-down/random, 1/8-1/32) e acordes de 1 tecla (8 formas) |
| TRANSPOSE (segurar) + OCTAVE | transposição ±semitons, oitava ±3; DOWN+UP juntos zera |
| RHYTHM PATTERN + PLAY/STOP, TAP TEMPO | bateria simples (usa kit bank 128 do SF2); andamento do host ou tap |
| D BEAM (SOLO SYNTH / EXPRESSION / ASSIGNABLE) | pad com o mouse (clique e arraste) |
| Alavanca | pitch bend (X) e modulação (Y) |
| CC 7, 71, 72, 73, 74, 91 | já mapeados como na tabela MIDI Implementation |

**Assign / MIDI learn:** clique com o **botão direito** em qualquer knob ou botão → "Atribuir MIDI CC", mexa no
controle físico. As atribuições ficam salvas no projeto. Todos os parâmetros também aparecem para automação no DAW.
Menu **MENU** → lista/limpa atribuições, carrega SoundFont, ajustes de split/arp/chord.

**Ainda sem função de áudio (apenas visual/atribuível):** SONG LIST, C.CANCEL, ◀◀ ▶▶, LEVEL, V-LINK, FAVORITE,
NUMERIC, WRITE, MIDI CONTROLLER, cursores esquerda/direita. Efeitos MFX/Chorus do JUNO-Di não existem.

## SoundFont
O plugin não traz sons. Coloque um `.sf2` em um destes lugares (ou use MENU → Carregar SoundFont):
`%APPDATA%\JunoDiVST\JunoDi.sf2`, `Documentos\JunoDiVST\JunoDi.sf2` ou ao lado do executável.
`docs/PARAMETROS.md` lista a Waveform List e o mapa MIDI do manual.

## Build local
```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```
(JUCE e TinySoundFont são baixados automaticamente.)

## GitHub + AppVeyor
```
git init && git add . && git commit -m "JunoDi VST"
git branch -M main
git remote add origin https://github.com/SEU_USUARIO/JunoDiVST.git
git push -u origin main
```
No AppVeyor: **New Project → GitHub → JunoDiVST → Add**. O `appveyor.yml` compila e publica os zips
(VST3 e Standalone) como *artifacts*. Para release automático em tags, ative o bloco `deploy` do arquivo.

## Avisos
- Nunca compilei este código aqui (sem JUCE no ambiente): o primeiro build no AppVeyor pode revelar pequenos erros de compilação.
- JUCE é AGPLv3/comercial: um repositório público deve ser AGPL (ou licencie o JUCE).
- "Roland" e "JUNO-Di" são marcas da Roland Corporation. A arte aqui é desenhada do zero (sem copiar as imagens do manual);
  não distribua comercialmente com esses nomes/aparência sem autorização.
