#include "StringSynth.h"
#include <algorithm>
#include <cmath>

namespace dsff
{
const EngineDefinition& engineDefinition (int index) noexcept
{
    //   uni det   saw   pls   sub   oct   harm  tilt pluck decay noise vib  vHz  bright key  gain
    static const EngineDefinition defs[10] = {
        { 5, 14.f, 0.80f,0.15f,0.00f,0.10f, 0.00f,1.0f, 0.0f, 1.0f, 0.00f,  7.f,5.2f, 1.00f,0.35f,0.80f }, // String Synth
        { 1,  3.f, 0.00f,0.00f,0.10f,0.00f, 0.00f,1.0f, 1.0f, 3.0f, 0.00f,  3.f,5.0f, 1.20f,0.50f,1.00f }, // Plucked
        { 7, 19.f, 0.85f,0.00f,0.15f,0.20f, 0.00f,1.0f, 0.0f, 1.0f, 0.05f, 12.f,5.6f, 0.90f,0.30f,0.80f }, // Cinematic
        { 5,  9.f, 0.65f,0.00f,0.30f,0.00f, 0.35f,2.0f, 0.0f, 1.0f, 0.02f,  8.f,4.8f, 0.55f,0.40f,0.90f }, // Warm
        { 5, 12.f, 0.60f,0.30f,0.55f,0.00f, 0.00f,1.0f, 0.0f, 1.0f, 0.03f,  6.f,4.2f, 0.32f,0.30f,0.85f }, // Dark
        { 3, 11.f, 0.80f,0.55f,0.25f,0.25f, 0.00f,1.0f, 0.0f, 1.0f, 0.00f, 16.f,5.8f, 1.60f,0.55f,0.75f }, // Dragon Lead
        { 7, 27.f, 0.70f,0.25f,0.20f,0.00f, 0.25f,1.2f, 0.0f, 1.0f, 0.04f,  9.f,3.6f, 0.65f,0.20f,0.75f }, // Fire Pad
        { 3,  8.f, 0.30f,0.00f,0.00f,0.25f, 0.75f,0.8f, 0.25f,4.0f, 0.02f, 10.f,5.0f, 1.45f,0.45f,0.85f }, // Fantasy
        { 7, 16.f, 0.80f,0.15f,0.30f,0.35f, 0.00f,1.0f, 0.0f, 1.0f, 0.06f, 11.f,5.4f, 1.15f,0.35f,0.75f }, // Epic
        { 5, 22.f, 0.55f,0.40f,0.25f,0.10f, 0.20f,0.6f, 0.55f,2.0f, 0.00f,  7.f,6.0f, 1.25f,0.40f,0.80f }  // Hybrid
    };
    return defs[std::clamp (index, 0, 9)];
}

void StringSynth::prepare (double sampleRate)
{
    sr = static_cast<float> (sampleRate);
    pluckBuffer.assign (static_cast<size_t> (sampleRate / 16.0) + 8, 0.0f); // hasta 16 Hz
}

float StringSynth::noise() noexcept
{
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return static_cast<float> (rng >> 8) * (2.0f / 16777216.0f) - 1.0f;
}

void StringSynth::start (int engine, float frequencyHz, float velocity, unsigned int seed) noexcept
{
    def = &engineDefinition (engine);
    rng = seed | 1u;
    for (int i = 0; i < maxUnison; ++i)
    {
        unisonOsc[i].reset (noise() * 0.5f + 0.5f);
        const float spread = def->unison > 1 ? (2.0f * i / float (def->unison - 1) - 1.0f) : 0.0f;
        // alterna los lados para que la desafinacion no quede cargada a un canal
        const float pos = spread * (i % 2 == 0 ? 0.85f : -0.85f);
        panL[i] = std::sqrt (0.5f * (1.0f - pos));
        panR[i] = std::sqrt (0.5f * (1.0f + pos));
    }
    pulseOsc.reset (0.25f);
    subOsc.reset (0.0f);
    octaveOsc.reset (noise() * 0.5f + 0.5f);
    harmonicPhase = 0.0f;
    vibratoPhase = noise() * 0.5f + 0.5f;
    pwmPhase = noise() * 0.5f + 0.5f;
    age = 0.0f;
    noiseState = 0.0f;
    pluckFilter = 0.0f;

    updatePitch (frequencyHz, 0.0f);

    if (def->pluckLevel > 0.0f)
    {
        // Excitacion: rafaga de ruido de un periodo, mas brillante con mas velocity.
        std::fill (pluckBuffer.begin(), pluckBuffer.end(), 0.0f);
        const int size = static_cast<int> (pluckBuffer.size());
        const int len = std::min (size - 2, static_cast<int> (pluckDelay) + 1);
        const float smooth = 0.15f + 0.8f * velocity;
        float lp = 0.0f, mean = 0.0f;
        for (int i = 0; i < len; ++i)
        {
            lp += smooth * (noise() - lp);
            pluckBuffer[static_cast<size_t> (i)] = lp;
            mean += lp;
        }
        mean /= static_cast<float> (len);
        for (int i = 0; i < len; ++i)
            pluckBuffer[static_cast<size_t> (i)] -= mean;
        pluckWrite = len;
    }
}

void StringSynth::updatePitch (float frequencyHz, float extraVibratoCents) noexcept
{
    const float depth = def->vibratoCents * std::min (1.0f, age * 1.6f) + extraVibratoCents;
    const float f = frequencyHz * std::exp2 (fastSine (vibratoPhase) * depth / 1200.0f);

    for (int i = 0; i < def->unison; ++i)
    {
        const float spread = def->unison > 1 ? (2.0f * i / float (def->unison - 1) - 1.0f) : 0.0f;
        unisonOsc[i].setFrequency (f * std::exp2 (spread * def->detuneCents / 1200.0f), sr);
    }
    pulseOsc.setFrequency (f * 1.002f, sr);
    subOsc.setFrequency (f * 0.5f, sr);
    octaveOsc.setFrequency (f * 2.003f, sr);
    harmonicInc = f / sr;
    harmonicCount = std::clamp (static_cast<int> (0.45f * sr / std::max (f, 1.0f)), 0, numHarmonics);

    // el filtro de un polo dentro del bucle retrasa ~0.25 samples
    pluckDelay = std::clamp (sr / std::max (f, 16.0f) - 0.25f, 2.0f,
                             static_cast<float> (pluckBuffer.size()) - 3.0f);
    pluckGain = std::pow (0.001f, 1.0f / (std::max (f, 16.0f) * def->pluckDecay));
}

void StringSynth::render (float& left, float& right) noexcept
{
    age += 1.0f / sr;
    vibratoPhase += def->vibratoHz / sr;
    if (vibratoPhase >= 1.0f) vibratoPhase -= 1.0f;
    pwmPhase += 0.37f / sr;
    if (pwmPhase >= 1.0f) pwmPhase -= 1.0f;

    float l = 0.0f, r = 0.0f, mono = 0.0f;

    if (def->sawLevel > 0.0f)
    {
        const float norm = def->sawLevel / std::sqrt (static_cast<float> (def->unison));
        for (int i = 0; i < def->unison; ++i)
        {
            const float s = unisonOsc[i].saw() * norm;
            l += s * panL[i];
            r += s * panR[i];
        }
    }
    if (def->pulseLevel > 0.0f)
        mono += pulseOsc.pulse (0.5f + 0.3f * fastSine (pwmPhase)) * def->pulseLevel * 0.45f;
    if (def->subLevel > 0.0f)
        mono += subOsc.sine() * def->subLevel * 0.6f;
    if (def->octaveLevel > 0.0f)
        mono += octaveOsc.saw() * def->octaveLevel * 0.5f;

    if (def->harmonicLevel > 0.0f)
    {
        float sum = 0.0f;
        for (int h = 1; h <= harmonicCount; ++h)
            sum += fastSine (harmonicPhase * static_cast<float> (h))
                   / std::pow (static_cast<float> (h), def->harmonicTilt);
        harmonicPhase += harmonicInc;
        if (harmonicPhase >= 1.0f) harmonicPhase -= 1.0f;
        mono += sum * def->harmonicLevel * 0.45f;
    }

    if (def->pluckLevel > 0.0f)
    {
        const int size = static_cast<int> (pluckBuffer.size());
        float readPos = static_cast<float> (pluckWrite) - pluckDelay;
        if (readPos < 0.0f) readPos += static_cast<float> (size);
        const int i0 = static_cast<int> (readPos);
        const int i1 = (i0 + 1) % size;
        const float frac = readPos - static_cast<float> (i0);
        const float x = pluckBuffer[static_cast<size_t> (i0 % size)] * (1.0f - frac)
                      + pluckBuffer[static_cast<size_t> (i1)] * frac;
        pluckFilter += 0.8f * (x - pluckFilter);
        pluckBuffer[static_cast<size_t> (pluckWrite)] = pluckFilter * pluckGain;
        pluckWrite = (pluckWrite + 1) % size;
        mono += x * def->pluckLevel * 1.5f;
    }

    if (def->bowNoise > 0.0f)
    {
        noiseState += 0.25f * (noise() - noiseState);
        mono += noiseState * def->bowNoise;
    }

    left  = (l + mono * 0.7071f) * def->gain;
    right = (r + mono * 0.7071f) * def->gain;
}
}
