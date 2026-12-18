#include "PsyBassProcessor.h"
#include "PsyBassEditor.h"
#include "PsyBassModels.h"

using namespace juce;

namespace
{
using Layout = AudioProcessorValueTreeState::ParameterLayout;
using StrFn  = std::function<String (float, int)>;

String fmtMs (float v, int)
{
    if (v < 10.0f)   return String (v, 1) + " ms";
    if (v < 1000.0f) return String (roundToInt (v)) + " ms";
    return String (v / 1000.0f, 2) + " s";
}
String fmtHz (float v, int)
{
    return v < 1000.0f ? String (roundToInt (v)) + " Hz" : String (v / 1000.0f, 2) + " kHz";
}
String fmtLfoHz (float v, int)   { return String (v, v < 10.0f ? 2 : 1) + " Hz"; }
String fmtPct (float v, int)     { return String (roundToInt (v * 100.0f)) + "%"; }
String fmtBiPct (float v, int)   { const int p = roundToInt (v * 100.0f); return (p > 0 ? "+" : "") + String (p) + "%"; }
String fmtDb (float v, int)      { return String (v, 1) + " dB"; }
String fmtSt (float v, int)      { const float r = std::round (v * 10.0f) / 10.0f; return (r > 0 ? "+" : "") + String (r, 1) + " st"; }
String fmtCt (float v, int)      { const int c = roundToInt (v); return (c > 0 ? "+" : "") + String (c) + " ct"; }

void addFloat (Layout& l, const char* id, const char* name, float lo, float hi, float def, float centre, StrFn fn)
{
    NormalisableRange<float> r (lo, hi);
    if (centre > lo && centre < hi) r.setSkewForCentre (centre);
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def,
                                                  AudioParameterFloatAttributes().withStringFromValueFunction (fn)));
}
void addInt (Layout& l, const char* id, const char* name, int lo, int hi, int def)
{
    l.add (std::make_unique<AudioParameterInt> (ParameterID { id, 1 }, name, lo, hi, def,
        AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return (v > 0 ? "+" : "") + String (v); })));
}
void addChoice (Layout& l, const char* id, const char* name, const StringArray& c, int def)
{
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, c, def));
}
void addBool (Layout& l, const char* id, const char* name, bool def)
{
    l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def));
}
} // namespace

AudioProcessorValueTreeState::ParameterLayout PsyBassProcessor::createLayout()
{
    Layout l;
    const StringArray oscWaves { "Saw", "Square", "Pulse", "Triangle", "Sine" };
    const StringArray subWaves { "Sine", "Triangle", "Square", "Saw" };
    StringArray divs;
    for (auto* d : psy::kLfoDivNames) divs.add (d);

    // globale
    addFloat (l, "volume",  "Volume",   -36.0f, 6.0f, -6.0f, 0.0f, fmtDb);
    addFloat (l, "glide",   "Glide",     0.0f, 1000.0f, 0.0f, 120.0f, fmtMs);
    addBool  (l, "legato",  "Legato", false);
    addBool  (l, "retrig",  "Phase Retrig", true);
    addFloat (l, "velSens", "Vel Sens",  0.0f, 1.0f, 0.3f, 0.0f, fmtPct);
    addFloat (l, "width",   "Width",     0.0f, 1.0f, 0.3f, 0.0f, fmtPct);

    // corda VB
    addFloat (l, "vbLevel",  "VB Level",  0.0f, 1.0f, 0.85f, 0.0f, fmtPct);
    addInt   (l, "vbOct",    "VB Octave", -2, 1, 0);
    addFloat (l, "vbWave",   "VB Wave",   0.0f, 1.0f, 0.5f, 0.0f, fmtPct);
    addFloat (l, "vbPick",   "VB Pick",   0.0f, 1.0f, 0.25f, 0.0f, fmtPct);
    addFloat (l, "vbPickup", "VB Pickup", 0.0f, 1.0f, 0.3f, 0.0f, fmtPct);
    addFloat (l, "vbDamper", "VB Damper", 0.0f, 1.0f, 0.5f, 0.0f, fmtPct);

    // oscillatori
    for (auto osc : { "A", "B" })
    {
        const String P = String ("osc") + osc;
        const String N = String ("Osc ") + osc + " ";
        auto id  = [&] (const char* s) { return (P + s); };
        auto nm  = [&] (const char* s) { return (N + s); };
        addChoice (l, id ("Wave").toRawUTF8(), nm ("Wave").toRawUTF8(), oscWaves, 0);
        addInt    (l, id ("Oct").toRawUTF8(), nm ("Octave").toRawUTF8(), -3, 2, 0);
        addInt    (l, id ("Semi").toRawUTF8(), nm ("Semi").toRawUTF8(), -12, 12, 0);
        addFloat  (l, id ("Fine").toRawUTF8(), nm ("Fine").toRawUTF8(), -100.0f, 100.0f, 0.0f, 0.0f, fmtCt);
        addFloat  (l, id ("Pw").toRawUTF8(), nm ("PW").toRawUTF8(), 0.05f, 0.95f, 0.5f, 0.0f, fmtPct);
        addInt    (l, id ("Voices").toRawUTF8(), nm ("Voices").toRawUTF8(), 1, 8, 1);
        addFloat  (l, id ("Detune").toRawUTF8(), nm ("Detune").toRawUTF8(), 0.0f, 1.0f, 0.2f, 0.0f, fmtPct);
        addFloat  (l, id ("Level").toRawUTF8(), nm ("Level").toRawUTF8(), 0.0f, 1.0f, 0.0f, 0.0f, fmtPct);
    }

    // sub + noise
    addChoice (l, "subWave",  "Sub Wave", subWaves, 0);
    addInt    (l, "subOct",   "Sub Octave", -2, 0, -1);
    addFloat  (l, "subLevel", "Sub Level", 0.0f, 1.0f, 0.3f, 0.0f, fmtPct);
    addBool   (l, "subThru",  "Sub Thru Filter", false);
    addFloat  (l, "noise",    "Noise", 0.0f, 1.0f, 0.0f, 0.0f, fmtPct);

    // filtro
    addChoice (l, "fType",  "Filter Type", { "LP 24", "LP 12", "BP 12", "HP 12" }, 0);
    addFloat  (l, "cutoff", "Cutoff", 20.0f, 20000.0f, 8000.0f, 600.0f, fmtHz);
    addFloat  (l, "reso",   "Resonance", 0.0f, 1.0f, 0.1f, 0.0f, fmtPct);
    addFloat  (l, "fDrive", "Filter Drive", 0.0f, 1.0f, 0.1f, 0.0f, fmtPct);
    addFloat  (l, "fEnv",   "Filter Env", -1.0f, 1.0f, 0.0f, 0.0f, fmtBiPct);
    addFloat  (l, "fKey",   "Key Track", 0.0f, 1.0f, 0.5f, 0.0f, fmtPct);
    addFloat  (l, "fVel",   "Filter Vel", 0.0f, 1.0f, 0.2f, 0.0f, fmtPct);

    addFloat (l, "fltA", "Flt Attack",  0.0f, 2000.0f, 0.5f, 50.0f, fmtMs);
    addFloat (l, "fltD", "Flt Decay",   1.0f, 3000.0f, 200.0f, 250.0f, fmtMs);
    addFloat (l, "fltS", "Flt Sustain", 0.0f, 1.0f, 0.0f, 0.0f, fmtPct);
    addFloat (l, "fltR", "Flt Release", 1.0f, 3000.0f, 60.0f, 250.0f, fmtMs);

    addFloat (l, "ampA", "Amp Attack",  0.0f, 2000.0f, 0.3f, 50.0f, fmtMs);
    addFloat (l, "ampD", "Amp Decay",   1.0f, 3000.0f, 400.0f, 250.0f, fmtMs);
    addFloat (l, "ampS", "Amp Sustain", 0.0f, 1.0f, 1.0f, 0.0f, fmtPct);
    addFloat (l, "ampR", "Amp Release", 1.0f, 3000.0f, 30.0f, 250.0f, fmtMs);

    addFloat (l, "pitchAmt", "Pitch Env", -48.0f, 48.0f, 0.0f, 0.0f, fmtSt);
    addFloat (l, "pitchDec", "Pitch Decay", 1.0f, 500.0f, 20.0f, 40.0f, fmtMs);

    // LFO
    addChoice (l, "lfoWave",  "LFO Wave", { "Sine", "Triangle", "Saw", "Square", "S&H" }, 0);
    addFloat  (l, "lfoRate",  "LFO Rate", 0.05f, 30.0f, 2.0f, 2.0f, fmtLfoHz);
    addBool   (l, "lfoSync",  "LFO Sync", true);
    addChoice (l, "lfoDiv",   "LFO Division", divs, 6);
    addFloat  (l, "lfoCut",   "LFO > Cutoff", -1.0f, 1.0f, 0.0f, 0.0f, fmtBiPct);
    addFloat  (l, "lfoPitch", "LFO > Pitch", -12.0f, 12.0f, 0.0f, 0.0f, fmtSt);
    addBool   (l, "lfoRetrig","LFO Retrig", false);

    // drive
    addChoice (l, "drvType", "Drive Type", { "Soft", "Hard", "Fold", "Asym" }, 0);
    addFloat  (l, "drvAmt",  "Drive", 0.0f, 36.0f, 0.0f, 0.0f, fmtDb);
    addFloat  (l, "drvMix",  "Drive Mix", 0.0f, 1.0f, 1.0f, 0.0f, fmtPct);

    return l;
}

//==============================================================================
PsyBassProcessor::PsyBassProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    for (int i = 0; i < psy::pCount; ++i)
    {
        raw[(size_t) i] = apvts.getRawParameterValue (psy::kParamIds[i]);
        jassert (raw[(size_t) i] != nullptr);
    }
}

bool PsyBassProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == AudioChannelSet::stereo() || out == AudioChannelSet::mono();
}

void PsyBassProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    engine.prepare (sampleRate);
    tmpR.assign ((size_t) jmax (samplesPerBlock, 4096), 0.0f);
}

void PsyBassProcessor::readParams()
{
    using namespace psy;
    auto v  = [this] (int i) { return raw[(size_t) i]->load(); };
    auto iv = [&] (int i) { return (int) std::lround (v (i)); };
    auto bv = [&] (int i) { return v (i) > 0.5f; };

    auto& p = params;
    p.volumeDb = v (pVolume); p.glideMs = v (pGlide); p.legato = bv (pLegato); p.retrig = bv (pRetrig);
    p.velSens = v (pVelSens); p.width = v (pWidth);
    p.vbLevel = v (pVbLevel); p.vbOct = iv (pVbOct); p.vbWave = v (pVbWave); p.vbPick = v (pVbPick);
    p.vbPickup = v (pVbPickup); p.vbDamper = v (pVbDamper);

    auto readOsc = [&] (EngineParams::Osc& o, int base)
    {
        o.wave = iv (base); o.oct = iv (base + 1); o.semi = iv (base + 2); o.fine = v (base + 3);
        o.pw = v (base + 4); o.voices = iv (base + 5); o.detune = v (base + 6); o.level = v (base + 7);
    };
    readOsc (p.oscA, pOscAWave);
    readOsc (p.oscB, pOscBWave);

    p.subWave = iv (pSubWave); p.subOct = iv (pSubOct); p.subLevel = v (pSubLevel); p.subThru = bv (pSubThru);
    p.noise = v (pNoise);
    p.fType = iv (pFType); p.cutoff = v (pCutoff); p.reso = v (pReso); p.fDrive = v (pFDrive);
    p.fEnv = v (pFEnv); p.fKey = v (pFKey); p.fVel = v (pFVel);
    p.fltA = v (pFltA); p.fltD = v (pFltD); p.fltS = v (pFltS); p.fltR = v (pFltR);
    p.ampA = v (pAmpA); p.ampD = v (pAmpD); p.ampS = v (pAmpS); p.ampR = v (pAmpR);
    p.pitchAmt = v (pPitchAmt); p.pitchDec = v (pPitchDec);
    p.lfoWave = iv (pLfoWave); p.lfoRate = v (pLfoRate); p.lfoSync = bv (pLfoSync); p.lfoDiv = iv (pLfoDiv);
    p.lfoCut = v (pLfoCut); p.lfoPitch = v (pLfoPitch); p.lfoRetrig = bv (pLfoRetrig);
    p.drvType = iv (pDrvType); p.drvDb = v (pDrvAmt); p.drvMix = v (pDrvMix);

    p.playing = false;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm())         p.bpm = *b;
            if (auto q = pos->getPpqPosition()) p.ppq = *q;
            p.playing = pos->getIsPlaying();
        }
    }
}

void PsyBassProcessor::handleMidi (const MidiMessage& m)
{
    if (m.isNoteOn())                               engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff())                         engine.noteOff (m.getNoteNumber());
    else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
    else if (m.isPitchWheel())                      engine.setBend ((float) (m.getPitchWheelValue() - 8192) / 8192.0f * 2.0f);
}

void PsyBassProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();

    readParams();
    engine.setParams (params);

    if ((int) tmpR.size() < n) tmpR.resize ((size_t) n);
    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : tmpR.data();

    int pos = 0;
    for (const auto meta : midi)
    {
        const int t = jlimit (0, n, meta.samplePosition);
        if (t > pos) { engine.render (L + pos, R + pos, t - pos); pos = t; }
        handleMidi (meta.getMessage());
    }
    if (pos < n) engine.render (L + pos, R + pos, n - pos);

    if (buffer.getNumChannels() == 1)
        for (int i = 0; i < n; ++i) L[i] = 0.5f * (L[i] + R[i]);

    // oscilloscopio
    int w = scopeWrite.load (std::memory_order_relaxed);
    for (int i = 0; i < n; ++i)
    {
        scopeBuffer[w] = 0.5f * (L[i] + R[i]);
        w = (w + 1) & (kScopeSize - 1);
    }
    scopeWrite.store (w, std::memory_order_release);
    scopeFreq.store (engine.displayFreq.load());
}

//==============================================================================
void PsyBassProcessor::loadModel (int index)
{
    const auto& models = psy::getModels();
    if (index < 0 || index >= (int) models.size()) return;
    currentModel = index;

    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<RangedAudioParameter*> (p))
        {
            rp->beginChangeGesture();
            rp->setValueNotifyingHost (rp->getDefaultValue());
            rp->endChangeGesture();
        }

    for (const auto& [id, val] : models[(size_t) index].values)
        if (auto* rp = apvts.getParameter (id))
        {
            rp->beginChangeGesture();
            rp->setValueNotifyingHost (rp->convertTo0to1 (val));
            rp->endChangeGesture();
        }
}

void PsyBassProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("model", currentModel.load(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void PsyBassProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto vt = ValueTree::fromXml (*xml);
            currentModel = (int) vt.getProperty ("model", 0);
            apvts.replaceState (vt);
        }
}

AudioProcessorEditor* PsyBassProcessor::createEditor() { return new PsyBassEditor (*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PsyBassProcessor(); }
