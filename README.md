# PsyBass v0.1

Synth di basso monofonico per psytrance (VST3 + app standalone per macOS).

## Pagine

**MODEL**: scegli un modello dal menu (o con le frecce < >) e regoli pochi controlli grandi, come sul VB-1:
STRING (Wave, Pick Pos, Pickup Pos, Damper), LAYERS (livello di ogni sorgente), TONE, PUNCH, DRIVE, SUB, OUTPUT.

**SYNTH**: tutti i parametri di sintesi:
- **VB STRING**: corda fisica Karplus-Strong in stile VB-1 (Pick = punto di plettrata, Pickup = posizione del pickup, Damper = smorzamento, Wave = da rotondo a brillante)
- **OSC A / OSC B**: Saw, Square, Pulse (PW), Triangle, Sine, con anti-aliasing, unison fino a 8 voci, detune, ottava/semitoni/fine
- **SUB OSC**: Sine, Triangle, Square, Saw; ottava 0 / -1 / -2; di default bypassa filtro e drive (low end pulito), con "Thru Filter" lo mandi nel filtro
- **NOISE**: per click e transienti
- **FILTER**: LP 24 ladder (stile Moog/Sylenth), LP 12, BP 12, HP 12, con drive in ingresso, envelope, key tracking, velocity
- **FILTER ENV / AMP ENV**: ADSR esponenziali, rapidi e "punchy"
- **PITCH ENV**: zap e click di attacco
- **LFO**: 5 forme d'onda, sync alla tempo di Cubase (4/1 ... 1/32, terzine, puntati), verso cutoff e pitch
- **DRIVE**: Soft, Hard, Fold, Asym, con mix
- **GLOBAL**: glide, legato, phase retrig (fase degli oscillatori sempre uguale a ogni nota, fondamentale nella psytrance), velocity, width, volume

**Oscilloscopio**: in AUTO si aggancia a 2 cicli della nota suonata (mostra anche frequenza e nota); spegni AUTO per lo zoom manuale. L'auto-gain tiene la forma d'onda sempre leggibile.

## Modelli

VB-1 Classic, VB-1 Dark Roll, VB-1 Bite, VB-1 Hybrid Saw, Full-On Saw Roll, HiTech Zap, Dark Rubber, Forest Gurgle, Acid Squelch, HiTech Metal, Sub Thump, Twin Saw Unison, Goa Square Roll.

## Build

1. Crea un nuovo repository GitHub (per es. `PsyBass`).
2. Carica tutti i file nella radice, compresa la cartella `.github/workflows/build-psybass.yml`.
3. In **Actions** parte la build. A fine build scarica l'artifact `PsyBass-VST3-mac`.
4. Estrai `PsyBass.vst3` in `~/Library/Audio/Plug-Ins/VST3/`.
5. Nel Terminale: `xattr -cr ~/Library/Audio/Plug-Ins/VST3/PsyBass.vst3`
6. In Cubase: Studio > VST Plug-in Manager > aggiorna. PsyBass si trova tra gli strumenti (Synth).

## Suggerimenti

- Scrivi le note intorno a E0-G0 nella notazione di Cubase (circa 41-49 Hz).
- Rolling classico: note da 1/16 sulle tre sedicesime dopo la cassa, con lunghezza intorno al 60%.
- I preset si salvano con il progetto. Per salvare i tuoi suoni usa i preset VST3 di Cubase.
