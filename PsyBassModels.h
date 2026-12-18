#pragma once
// Modelli (preset di fabbrica). Valori in unita' reali: choice = indice, bool = 0/1.
// Tutto cio' che non e' indicato torna al valore di default.
#include <vector>
#include <utility>

namespace psy
{
struct Model
{
    const char* name;
    const char* desc;
    std::vector<std::pair<const char*, float>> values;
};

inline const std::vector<Model>& getModels()
{
    static const std::vector<Model> models =
    {
        { "VB-1 Classic",
          "La corda virtuale stile Steinberg VB-1: pluck rotondo con decay naturale. PICK e PICKUP cambiano il colore, DAMPER la lunghezza. Il rolling bass della full-on classica.",
          { { "vbLevel", 0.85f }, { "subLevel", 0.25f } } },

        { "VB-1 Dark Roll",
          "VB-1 scurito e smorzato, per rolling notturni: filtro chiuso con un filo di envelope e saturazione morbida.",
          { { "vbWave", 0.3f }, { "vbPick", 0.35f }, { "vbPickup", 0.2f }, { "vbDamper", 0.68f },
            { "cutoff", 1100.0f }, { "reso", 0.25f }, { "fEnv", 0.25f }, { "fltD", 140.0f },
            { "drvType", 0 }, { "drvAmt", 6.0f }, { "drvMix", 0.5f }, { "subLevel", 0.3f } } },

        { "VB-1 Bite",
          "VB-1 brillante con plettrata vicino al ponte, click di pitch e drive asimmetrico: attacco che buca il mix.",
          { { "vbWave", 0.85f }, { "vbPick", 0.08f }, { "vbPickup", 0.12f }, { "vbDamper", 0.6f },
            { "cutoff", 2600.0f }, { "reso", 0.35f }, { "fEnv", 0.4f }, { "fltD", 80.0f },
            { "pitchAmt", 12.0f }, { "pitchDec", 6.0f },
            { "drvType", 3 }, { "drvAmt", 9.0f }, { "drvMix", 0.6f }, { "subLevel", 0.25f } } },

        { "VB-1 Hybrid Saw",
          "Corda VB-1 sommata a un dente di sega nel ladder: il corpo del VB con il morso di un synth.",
          { { "vbLevel", 0.7f }, { "oscALevel", 0.45f },
            { "cutoff", 700.0f }, { "reso", 0.3f }, { "fEnv", 0.45f }, { "fltD", 110.0f },
            { "drvType", 3 }, { "drvAmt", 6.0f }, { "drvMix", 0.5f }, { "subLevel", 0.3f } } },

        { "Full-On Saw Roll",
          "Il classico basso Sylenth da full-on: saw singolo, ladder 24 dB chiuso, envelope corto sul filtro. Prova note da 1/16 con la cassa ogni quarto.",
          { { "vbLevel", 0.0f }, { "oscAWave", 0 }, { "oscALevel", 0.9f },
            { "cutoff", 160.0f }, { "reso", 0.3f }, { "fEnv", 0.6f }, { "fltD", 110.0f }, { "fltR", 50.0f }, { "fKey", 0.6f },
            { "ampA", 0.2f }, { "ampD", 220.0f }, { "ampS", 0.6f }, { "ampR", 20.0f },
            { "subLevel", 0.35f }, { "drvAmt", 4.0f } } },

        { "HiTech Zap",
          "Hi-tech in stile Crazy Astronaut: saw + square un'ottava sopra, risonanza alta, pitch envelope veloce che fa lo zap e hard clip. Perfetto a 180+ BPM.",
          { { "vbLevel", 0.0f }, { "oscAWave", 0 }, { "oscALevel", 0.8f },
            { "oscBWave", 1 }, { "oscBOct", 1 }, { "oscBLevel", 0.3f },
            { "cutoff", 110.0f }, { "reso", 0.6f }, { "fEnv", 0.85f }, { "fltD", 50.0f }, { "fltR", 25.0f }, { "fVel", 0.3f },
            { "pitchAmt", 24.0f }, { "pitchDec", 10.0f },
            { "ampA", 0.1f }, { "ampD", 130.0f }, { "ampS", 0.3f }, { "ampR", 12.0f },
            { "drvType", 1 }, { "drvAmt", 12.0f }, { "drvMix", 0.7f },
            { "subLevel", 0.35f }, { "noise", 0.04f } } },

        { "Dark Rubber",
          "Darkpsy gommoso alla Kindzadza: square + saw leggermente scordato, risonanza piena, LFO in sync sul cutoff, wavefolder e glide in legato.",
          { { "vbLevel", 0.0f }, { "oscAWave", 1 }, { "oscALevel", 0.7f },
            { "oscBWave", 0 }, { "oscBFine", 12.0f }, { "oscBLevel", 0.5f },
            { "cutoff", 240.0f }, { "reso", 0.65f }, { "fEnv", 0.5f }, { "fltD", 170.0f }, { "fltS", 0.1f },
            { "lfoWave", 0 }, { "lfoSync", 1 }, { "lfoDiv", 6 }, { "lfoCut", 0.25f },
            { "pitchAmt", -7.0f }, { "pitchDec", 45.0f },
            { "drvType", 2 }, { "drvAmt", 10.0f }, { "drvMix", 0.45f },
            { "glide", 35.0f }, { "legato", 1 }, { "subLevel", 0.35f } } },

        { "Forest Gurgle",
          "Basso forest/dark: passa-banda risonante, sample & hold in 1/32 sul cutoff, saturazione asimmetrica. Gorgoglio organico.",
          { { "vbLevel", 0.0f }, { "oscAWave", 0 }, { "oscALevel", 0.7f },
            { "oscBWave", 2 }, { "oscBPw", 0.2f }, { "oscBLevel", 0.4f },
            { "fType", 2 }, { "cutoff", 420.0f }, { "reso", 0.8f }, { "fEnv", 0.45f }, { "fltD", 220.0f },
            { "lfoWave", 4 }, { "lfoSync", 1 }, { "lfoDiv", 7 }, { "lfoCut", 0.35f },
            { "drvType", 3 }, { "drvAmt", 8.0f }, { "drvMix", 0.6f }, { "subLevel", 0.4f } } },

        { "Acid Squelch",
          "Acid 303-style: saw nel ladder con risonanza alta, envelope sensibile alla velocity e glide in legato.",
          { { "vbLevel", 0.0f }, { "oscAWave", 0 }, { "oscALevel", 0.85f },
            { "cutoff", 280.0f }, { "reso", 0.85f }, { "fEnv", 0.7f }, { "fltD", 190.0f }, { "fVel", 0.6f },
            { "glide", 70.0f }, { "legato", 1 },
            { "drvType", 0 }, { "drvAmt", 10.0f }, { "drvMix", 0.8f }, { "subLevel", 0.25f } } },

        { "HiTech Metal",
          "Pulse stretta + saw una quinta sopra, pitch envelope estremo e hard clip: basso metallico e tagliente da hi-tech moderna.",
          { { "vbLevel", 0.0f }, { "oscAWave", 2 }, { "oscAPw", 0.12f }, { "oscALevel", 0.8f },
            { "oscBWave", 0 }, { "oscBOct", 1 }, { "oscBSemi", 7 }, { "oscBLevel", 0.3f },
            { "cutoff", 480.0f }, { "reso", 0.7f }, { "fEnv", 0.6f }, { "fltD", 40.0f },
            { "pitchAmt", 36.0f }, { "pitchDec", 4.0f },
            { "ampD", 110.0f }, { "ampS", 0.2f }, { "ampR", 10.0f },
            { "drvType", 1 }, { "drvAmt", 18.0f }, { "drvMix", 0.5f },
            { "noise", 0.07f }, { "subLevel", 0.3f } } },

        { "Sub Thump",
          "Quasi solo sub: sinusoide sulla fondamentale con un tocco di triangolo e un thump di pitch. Per layer o progressive.",
          { { "vbLevel", 0.0f }, { "oscAWave", 3 }, { "oscALevel", 0.35f },
            { "subWave", 0 }, { "subOct", 0 }, { "subLevel", 0.9f },
            { "cutoff", 500.0f }, { "fEnv", 0.3f }, { "fltD", 80.0f },
            { "pitchAmt", 12.0f }, { "pitchDec", 25.0f },
            { "ampD", 200.0f }, { "ampS", 0.15f }, { "ampR", 20.0f } } },

        { "Twin Saw Unison",
          "Due saw in unison con detune e un po' di stereo: basso largo e grosso. Alza WIDTH con cautela, il sub resta mono al centro.",
          { { "vbLevel", 0.0f },
            { "oscAWave", 0 }, { "oscAVoices", 4 }, { "oscADetune", 0.25f }, { "oscALevel", 0.6f },
            { "oscBWave", 0 }, { "oscBVoices", 4 }, { "oscBDetune", 0.45f }, { "oscBFine", -8.0f }, { "oscBLevel", 0.5f },
            { "width", 0.6f },
            { "cutoff", 200.0f }, { "reso", 0.3f }, { "fEnv", 0.55f }, { "fltD", 130.0f },
            { "drvType", 0 }, { "drvAmt", 5.0f }, { "drvMix", 0.6f }, { "subLevel", 0.4f } } },

        { "Goa Square Roll",
          "Square vuota e gommosa da goa/old-school, con square un'ottava sotto per il corpo.",
          { { "vbLevel", 0.0f }, { "oscAWave", 1 }, { "oscALevel", 0.8f },
            { "oscBWave", 1 }, { "oscBOct", -1 }, { "oscBLevel", 0.3f },
            { "cutoff", 280.0f }, { "reso", 0.4f }, { "fEnv", 0.5f }, { "fltD", 140.0f },
            { "ampD", 300.0f }, { "ampS", 0.5f },
            { "drvType", 0 }, { "drvAmt", 6.0f }, { "subLevel", 0.25f } } },
    };
    return models;
}
} // namespace psy
