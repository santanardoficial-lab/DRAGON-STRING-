#pragma once
#include "StringSynth.h"
#include "Parameters.h"

namespace dsff
{
// Ajustes comunes a todas las voces, recalculados cada bloque corto.
struct VoiceControls
{
    float attack = 0.01f, decay = 0.2f, sustain = 0.8f, release = 0.3f;
    float cutoff = 8000.0f, resonance = 0.2f;
    int   filterType = 0;
    float pitchBend = 0.0f;   // semitonos
    float modWheel = 0.0f;    // 0..1
};

class Voice
{
public:
    void prepare (double sampleRate);
    void noteOn (int engine, int note, float velocity, unsigned long long order) noexcept;
    void glideTo (int note) noexcept;          // legato: sin reiniciar la envolvente
    void noteOff() noexcept;
    void kill() noexcept;                      // silencio inmediato
    void render (float* left, float* right, int numSamples, const VoiceControls& c) noexcept;

    bool isActive() const noexcept      { return stage != Stage::idle; }
    bool isReleasing() const noexcept   { return stage == Stage::release; }
    int  note() const noexcept          { return stage == Stage::stealing ? pendingNote : currentNote; }
    float level() const noexcept        { return env; }
    unsigned long long age() const noexcept { return startOrder; }

    bool keyHeld = false;
    bool sustained = false;

private:
    enum class Stage { idle, attack, decay, sustain, release, stealing };
    void begin (int engine, int note, float velocity) noexcept;
    float nextEnvelope (const VoiceControls& c) noexcept;

    struct Svf { float ic1 = 0.0f, ic2 = 0.0f; };

    StringSynth synth;
    Svf svfL, svfR;
    Stage stage = Stage::idle;
    float sr = 44100.0f;
    float env = 0.0f, releaseStep = 0.0f, stealStep = 0.0f;
    float velocity = 1.0f, currentPitch = 60.0f, targetPitch = 60.0f;
    int currentNote = -1;
    int pendingNote = -1, pendingEngine = 0;
    float pendingVelocity = 0.0f;
    unsigned long long startOrder = 0;
};
}
