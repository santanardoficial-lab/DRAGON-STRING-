#pragma once
#include "Oscillator.h"
#include <vector>

namespace dsff
{
// Receta de cada uno de los 10 motores de cuerda.
struct EngineDefinition
{
    int   unison;        // numero de sierras desafinadas (1..7)
    float detuneCents;   // desafinacion maxima
    float sawLevel, pulseLevel, subLevel;
    float octaveLevel;   // sierra una octava arriba
    float harmonicLevel; // parciales senoidales
    float harmonicTilt;  // caida de los parciales
    float pluckLevel;    // cuerda pulsada Karplus-Strong
    float pluckDecay;    // T60 en segundos
    float bowNoise;      // ruido de arco
    float vibratoCents, vibratoHz;
    float brightness;    // multiplicador del corte
    float keyTrack;      // seguimiento del teclado en el filtro
    float gain;
};

const EngineDefinition& engineDefinition (int index) noexcept;

// Generador de una nota: seccion de cuerdas estereo.
class StringSynth
{
public:
    void prepare (double sampleRate);
    void start (int engine, float frequencyHz, float velocity, unsigned int seed) noexcept;
    // Llamar cada pocos samples para actualizar la afinacion.
    void updatePitch (float frequencyHz, float extraVibratoCents) noexcept;
    void render (float& left, float& right) noexcept;
    const EngineDefinition& definition() const noexcept { return *def; }

private:
    static constexpr int maxUnison = 7;
    static constexpr int numHarmonics = 6;

    float noise() noexcept;

    const EngineDefinition* def = &engineDefinition (0);
    float sr = 44100.0f;
    Oscillator unisonOsc[maxUnison];
    Oscillator pulseOsc, subOsc, octaveOsc;
    float panL[maxUnison] {}, panR[maxUnison] {};
    float harmonicPhase = 0.0f, harmonicInc = 0.0f;
    int   harmonicCount = numHarmonics;
    float vibratoPhase = 0.0f, pwmPhase = 0.0f, age = 0.0f;
    float noiseState = 0.0f;
    unsigned int rng = 1u;

    std::vector<float> pluckBuffer;   // reservado en prepare()
    int   pluckWrite = 0;
    float pluckDelay = 100.0f, pluckFilter = 0.0f, pluckGain = 0.99f;
};
}
