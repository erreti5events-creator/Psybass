#pragma once

namespace psy
{
// Ordine identico a kParamIds
enum ParamIndex
{
    pVolume, pGlide, pLegato, pRetrig, pVelSens, pWidth,
    pVbLevel, pVbOct, pVbWave, pVbPick, pVbPickup, pVbDamper,
    pOscAWave, pOscAOct, pOscASemi, pOscAFine, pOscAPw, pOscAVoices, pOscADetune, pOscALevel,
    pOscBWave, pOscBOct, pOscBSemi, pOscBFine, pOscBPw, pOscBVoices, pOscBDetune, pOscBLevel,
    pSubWave, pSubOct, pSubLevel, pSubThru,
    pNoise,
    pFType, pCutoff, pReso, pFDrive, pFEnv, pFKey, pFVel,
    pFltA, pFltD, pFltS, pFltR,
    pAmpA, pAmpD, pAmpS, pAmpR,
    pPitchAmt, pPitchDec,
    pLfoWave, pLfoRate, pLfoSync, pLfoDiv, pLfoCut, pLfoPitch, pLfoRetrig,
    pDrvType, pDrvAmt, pDrvMix,
    pCount
};

static const char* const kParamIds[pCount] =
{
    "volume", "glide", "legato", "retrig", "velSens", "width",
    "vbLevel", "vbOct", "vbWave", "vbPick", "vbPickup", "vbDamper",
    "oscAWave", "oscAOct", "oscASemi", "oscAFine", "oscAPw", "oscAVoices", "oscADetune", "oscALevel",
    "oscBWave", "oscBOct", "oscBSemi", "oscBFine", "oscBPw", "oscBVoices", "oscBDetune", "oscBLevel",
    "subWave", "subOct", "subLevel", "subThru",
    "noise",
    "fType", "cutoff", "reso", "fDrive", "fEnv", "fKey", "fVel",
    "fltA", "fltD", "fltS", "fltR",
    "ampA", "ampD", "ampS", "ampR",
    "pitchAmt", "pitchDec",
    "lfoWave", "lfoRate", "lfoSync", "lfoDiv", "lfoCut", "lfoPitch", "lfoRetrig",
    "drvType", "drvAmt", "drvMix"
};

static constexpr int kNumLfoDivs = 14;
static const char* const kLfoDivNames[kNumLfoDivs] =
    { "4/1", "2/1", "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/4T", "1/8T", "1/16T", "1/4D", "1/8D", "1/16D" };
// durata di un ciclo in quarti (beat)
static const float kLfoDivBeats[kNumLfoDivs] =
    { 16.0f, 8.0f, 4.0f, 2.0f, 1.0f, 0.5f, 0.25f, 0.125f, 2.0f / 3.0f, 1.0f / 3.0f, 1.0f / 6.0f, 1.5f, 0.75f, 0.375f };
} // namespace psy
