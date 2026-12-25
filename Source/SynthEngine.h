#pragma once
#include "Voice.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>

namespace dsff
{
// Polifonia, modos de voz y mensajes MIDI, con precision de sample.
class SynthEngine
{
public:
    static constexpr int numVoices = 16;

    void prepare (double sampleRate);
    void reset() noexcept;
    void render (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi, const ParamSnapshot& p);
    int activeVoices() const noexcept;

private:
    void handleMidi (const juce::MidiMessage& m, int engine) noexcept;
    void noteOn (int note, float velocity, int engine) noexcept;
    void noteOff (int note) noexcept;
    void allNotesOff() noexcept;
    Voice& chooseVoice() noexcept;
    void renderRange (juce::AudioBuffer<float>& buffer, int start, int num) noexcept;

    std::array<Voice, numVoices> voices;
    std::array<int, 128> heldStack {};   // notas pulsadas (modos mono/legato)
    int heldCount = 0;
    int voiceMode = 0;
    bool sustainPedal = false;
    unsigned long long noteCounter = 0;
    VoiceControls controls;
    float targetCutoff = 8000.0f, smoothedCutoff = 8000.0f;
    double sr = 44100.0;
};
}
