#include "SynthEngine.h"
#include <cmath>

namespace dsff
{
void SynthEngine::prepare (double sampleRate)
{
    sr = sampleRate;
    for (auto& v : voices) v.prepare (sampleRate);
    reset();
}

void SynthEngine::reset() noexcept
{
    for (auto& v : voices) v.kill();
    heldCount = 0;
    sustainPedal = false;
    controls.pitchBend = 0.0f;
    controls.modWheel = 0.0f;
}

int SynthEngine::activeVoices() const noexcept
{
    int n = 0;
    for (const auto& v : voices) n += v.isActive() ? 1 : 0;
    return n;
}

Voice& SynthEngine::chooseVoice() noexcept
{
    for (auto& v : voices)
        if (! v.isActive()) return v;

    Voice* best = nullptr;
    for (auto& v : voices)                       // primero las que se apagan
        if (v.isReleasing() && (best == nullptr || v.level() < best->level()))
            best = &v;
    if (best != nullptr) return *best;

    best = &voices[0];
    for (auto& v : voices)
        if (v.age() < best->age()) best = &v;
    return *best;
}

void SynthEngine::noteOn (int note, float velocity, int engine) noexcept
{
    // mantiene la pila sin duplicados
    int w = 0;
    for (int i = 0; i < heldCount; ++i)
        if (heldStack[(size_t) i] != note) heldStack[(size_t) w++] = heldStack[(size_t) i];
    heldCount = w;
    const bool hadHeld = heldCount > 0;
    heldStack[(size_t) heldCount++] = note;

    if (voiceMode == 0)
    {
        for (auto& v : voices)
            if (v.isActive() && v.note() == note && ! v.isReleasing()) v.noteOff();
        chooseVoice().noteOn (engine, note, velocity, ++noteCounter);
        return;
    }

    auto& mono = voices[0];
    if (voiceMode == 2 && hadHeld && mono.isActive())
        mono.glideTo (note);
    else
        mono.noteOn (engine, note, velocity, ++noteCounter);
}

void SynthEngine::noteOff (int note) noexcept
{
    int w = 0;
    for (int i = 0; i < heldCount; ++i)
        if (heldStack[(size_t) i] != note) heldStack[(size_t) w++] = heldStack[(size_t) i];
    heldCount = w;

    if (voiceMode != 0)
    {
        auto& mono = voices[0];
        if (mono.note() != note) return;
        if (heldCount > 0)      mono.glideTo (heldStack[(size_t) heldCount - 1]);
        else if (sustainPedal)  mono.sustained = true;
        else                    mono.noteOff();
        return;
    }

    for (auto& v : voices)
        if (v.isActive() && v.note() == note && v.keyHeld)
        {
            if (sustainPedal) { v.keyHeld = false; v.sustained = true; }
            else v.noteOff();
        }
}

void SynthEngine::allNotesOff() noexcept
{
    heldCount = 0;
    sustainPedal = false;
    for (auto& v : voices) v.noteOff();
}

void SynthEngine::handleMidi (const juce::MidiMessage& m, int engine) noexcept
{
    if (m.isNoteOn())              noteOn (m.getNoteNumber(), m.getFloatVelocity(), engine);
    else if (m.isNoteOff())        noteOff (m.getNoteNumber());
    else if (m.isPitchWheel())     controls.pitchBend = (float) (m.getPitchWheelValue() - 8192) / 8192.0f * 2.0f;
    else if (m.isAllSoundOff())    { for (auto& v : voices) v.kill(); heldCount = 0; }
    else if (m.isAllNotesOff())    allNotesOff();
    else if (m.isController())
    {
        const int cc = m.getControllerNumber();
        if (cc == 1)        controls.modWheel = (float) m.getControllerValue() / 127.0f;
        else if (cc == 64)
        {
            sustainPedal = m.getControllerValue() >= 64;
            if (! sustainPedal)
                for (auto& v : voices)
                    if (v.sustained) { v.sustained = false; v.noteOff(); }
        }
        else if (cc == 121) { controls.pitchBend = 0.0f; controls.modWheel = 0.0f; }
    }
}

void SynthEngine::renderRange (juce::AudioBuffer<float>& buffer, int start, int num) noexcept
{
    constexpr int chunk = 32;
    const float coeff = 1.0f - std::exp (-(float) chunk / (0.02f * (float) sr));
    auto* left = buffer.getWritePointer (0);
    auto* right = buffer.getWritePointer (1);

    while (num > 0)
    {
        const int n = juce::jmin (chunk, num);
        smoothedCutoff += (targetCutoff - smoothedCutoff) * coeff;
        controls.cutoff = smoothedCutoff;
        for (auto& v : voices) v.render (left + start, right + start, n, controls);
        start += n;
        num -= n;
    }
}

// buffer debe ser estereo y venir limpio.
void SynthEngine::render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, const ParamSnapshot& p)
{
    const int engine = juce::roundToInt (p[pEngine]);
    const int newMode = juce::roundToInt (p[pVoiceMode]);
    if (newMode != voiceMode) { allNotesOff(); voiceMode = newMode; }

    controls.attack = p[pAttack];
    controls.decay = p[pDecay];
    controls.sustain = p[pSustain];
    controls.release = p[pRelease];
    controls.resonance = p[pResonance];
    controls.filterType = juce::roundToInt (p[pFilterType]);
    targetCutoff = p[pCutoff];

    const int total = buffer.getNumSamples();
    int position = 0;
    for (const auto metadata : midi)
    {
        const int at = juce::jlimit (position, total, metadata.samplePosition);
        renderRange (buffer, position, at - position);
        position = at;
        // los mensajes largos (sysex) se ignoran para no reservar memoria
        if (metadata.numBytes <= 3)
            handleMidi (metadata.getMessage(), engine);
    }
    renderRange (buffer, position, total - position);
}
}
