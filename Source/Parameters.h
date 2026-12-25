#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// Orden fijo de todos los parametros automatizables.
// Los presets de fabrica almacenan sus valores en este mismo orden.
namespace dsff
{
enum ParamIndex
{
    pEngine, pAttack, pDecay, pSustain, pRelease,
    pCutoff, pResonance, pFilterType, pVoiceMode,
    pDistFreq, pDistDepth, pDistMix,
    pChorusRate, pChorusDepth, pChorusMix,
    pSyncLeft, pSyncRight,
    pDelayTime, pDelayFeedback, pDelayMix,
    pRevSize, pRevDamping, pRevSoftness, pRevMix,
    pWidth, pPan, pVolume,
    kNumParams
};

inline const char* const paramIds[kNumParams] = {
    "engine", "attack", "decay", "sustain", "release",
    "cutoff", "resonance", "filterType", "voiceMode",
    "distFreq", "distDepth", "distMix",
    "chorusRate", "chorusDepth", "chorusMix",
    "syncLeft", "syncRight",
    "delayTime", "delayFeedback", "delayMix",
    "revSize", "revDamping", "revSoftness", "revMix",
    "width", "pan", "volume"
};

inline juce::StringArray engineNames()
{
    return { "String Synth", "Plucked Strings", "Cinematic Strings", "Warm Strings", "Dark Strings",
             "Dragon Lead", "Fire Pad", "Fantasy Strings", "Epic Strings", "Hybrid Synth Strings" };
}
inline juce::StringArray filterTypeNames() { return { "Low Pass", "High Pass", "Band Pass" }; }
inline juce::StringArray voiceModeNames()  { return { "Poly", "Mono", "Legato" }; }
inline juce::StringArray syncNames()
{
    return { "Libre", "1/32", "1/16T", "1/16", "1/8T", "1/16D", "1/8", "1/4T", "1/8D",
             "1/4", "1/2T", "1/4D", "1/2", "1/1" };
}
// Duracion en negras de cada valor de syncNames(); 0 = tiempo libre.
inline constexpr float syncBeats[] = { 0.0f, 0.125f, 1.0f / 6.0f, 0.25f, 1.0f / 3.0f, 0.375f, 0.5f,
                                       2.0f / 3.0f, 0.75f, 1.0f, 4.0f / 3.0f, 1.5f, 2.0f, 4.0f };

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

// Valores actuales (en unidades reales), leidos una vez por bloque de audio.
struct ParamSnapshot
{
    float v[kNumParams] {};
    float operator[] (int i) const noexcept { return v[i]; }
};
}
