#include "Voice.h"
#include <algorithm>
#include <cmath>

namespace dsff
{
void Voice::prepare (double sampleRate)
{
    sr = static_cast<float> (sampleRate);
    synth.prepare (sampleRate);
    kill();
}

void Voice::kill() noexcept
{
    stage = Stage::idle;
    env = 0.0f;
    currentNote = pendingNote = -1;
    keyHeld = sustained = false;
    svfL = {};
    svfR = {};
}

void Voice::begin (int engine, int note, float vel) noexcept
{
    currentNote = note;
    velocity = vel;
    currentPitch = targetPitch = static_cast<float> (note);
    svfL = {};
    svfR = {};
    env = 0.0f;
    stage = Stage::attack;
    const float hz = 440.0f * std::exp2 ((static_cast<float> (note) - 69.0f) / 12.0f);
    synth.start (engine, hz, vel, static_cast<unsigned int> (startOrder * 2654435761u + static_cast<unsigned int> (note)));
}

void Voice::noteOn (int engine, int note, float vel, unsigned long long order) noexcept
{
    startOrder = order;
    keyHeld = true;
    sustained = false;

    if (stage != Stage::idle && env > 0.001f)
    {
        // robo de voz: fundido de 4 ms antes de empezar la nueva nota (sin clicks)
        pendingEngine = engine;
        pendingNote = note;
        pendingVelocity = vel;
        stealStep = env / (0.004f * sr);
        stage = Stage::stealing;
        return;
    }
    begin (engine, note, vel);
}

void Voice::glideTo (int note) noexcept
{
    if (stage == Stage::stealing) { pendingNote = note; return; }
    currentNote = note;
    targetPitch = static_cast<float> (note);
    if (stage == Stage::release) stage = Stage::sustain;
    keyHeld = true;
    sustained = false;
}

void Voice::noteOff() noexcept
{
    keyHeld = false;
    if (stage == Stage::idle || stage == Stage::release) return;
    if (stage == Stage::stealing)
    {
        // la nota pendiente se solto antes de sonar: se descarta tras el fundido
        pendingNote = -1;
        return;
    }
    releaseStep = -1.0f;    // se calcula con el release actual
    stage = Stage::release;
}

float Voice::nextEnvelope (const VoiceControls& c) noexcept
{
    switch (stage)
    {
        case Stage::attack:
            env += 1.0f / (std::max (0.002f, c.attack) * sr);
            if (env >= 1.0f) { env = 1.0f; stage = Stage::decay; }
            break;
        case Stage::decay:
            env += (c.sustain - env) * (1.0f - std::exp (-4.0f / (std::max (0.002f, c.decay) * sr)));
            if (std::abs (env - c.sustain) < 0.001f) stage = Stage::sustain;
            break;
        case Stage::sustain:
            env += (c.sustain - env) * 0.002f;
            break;
        case Stage::release:
            if (releaseStep < 0.0f)
                releaseStep = std::max (env, 0.001f) / (std::max (0.005f, c.release) * sr);
            env -= releaseStep;
            if (env <= 0.0f) kill();
            break;
        case Stage::stealing:
            env -= stealStep;
            if (env <= 0.0f)
            {
                env = 0.0f;
                if (pendingNote >= 0) { begin (pendingEngine, pendingNote, pendingVelocity); pendingNote = -1; }
                else kill();
            }
            break;
        case Stage::idle:
            break;
    }
    return env;
}

void Voice::render (float* left, float* right, int numSamples, const VoiceControls& c) noexcept
{
    if (! isActive()) return;

    // Portamento corto para legato
    const float glide = 1.0f - std::exp (-static_cast<float> (numSamples) / (0.04f * sr));
    currentPitch += (targetPitch - currentPitch) * glide;
    const float hz = 440.0f * std::exp2 ((currentPitch + c.pitchBend - 69.0f) / 12.0f);
    synth.updatePitch (hz, c.modWheel * 45.0f);

    const auto& def = synth.definition();
    const float keyFactor = std::exp2 ((currentPitch - 60.0f) / 12.0f * def.keyTrack);
    const float velFactor = std::exp2 ((velocity - 0.75f) * 1.4f);
    const float fc = std::clamp (c.cutoff * def.brightness * keyFactor * velFactor * (1.0f + 1.5f * c.modWheel),
                                 20.0f, std::min (20000.0f, 0.45f * sr));

    // Filtro de estado variable (TPT)
    const float g = std::tan (3.14159265f * fc / sr);
    const float k = 2.0f - 1.92f * std::clamp (c.resonance, 0.0f, 1.0f);
    const float a1 = 1.0f / (1.0f + g * (g + k));
    const float a2 = g * a1;
    const float a3 = g * a2;
    const int type = c.filterType;

    auto process = [&] (Svf& s, float x) noexcept
    {
        const float v3 = x - s.ic2;
        const float v1 = a1 * s.ic1 + a2 * v3;
        const float v2 = s.ic2 + a2 * s.ic1 + a3 * v3;
        s.ic1 = 2.0f * v1 - s.ic1;
        s.ic2 = 2.0f * v2 - s.ic2;
        if (type == 1) return x - k * v1 - v2;   // paso alto
        if (type == 2) return v1 * k * 1.4f;     // paso banda
        return v2;                               // paso bajo
    };

    for (int i = 0; i < numSamples && isActive(); ++i)
    {
        const float e = nextEnvelope (c);
        if (! isActive()) break;

        float l = 0.0f, r = 0.0f;
        synth.render (l, r);
        const float amp = e * (0.2f + 0.8f * velocity * velocity) * 0.46f;
        left[i]  += process (svfL, l) * amp;
        right[i] += process (svfR, r) * amp;
    }
}
}
