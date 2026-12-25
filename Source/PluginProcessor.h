#pragma once
#include "Effects.h"
#include "PresetManager.h"
#include "SynthEngine.h"

class DragonStringProcessor : public juce::AudioProcessor
{
public:
    DragonStringProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    int getNumPrograms() override { return dsff::PresetManager::numPresets; }
    int getCurrentProgram() override { return juce::jmax (0, presets.currentIndex()); }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}   // presets de fabrica: solo lectura

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // --- comunicacion con la interfaz (sin bloqueos) ---
    void uiNoteOn (int note, float velocity) noexcept  { pushUiNote (note, velocity); }
    void uiNoteOff (int note) noexcept                 { pushUiNote (note, 0.0f); }
    bool isNoteActive (int note) const noexcept        { return activeNotes[(size_t) note].load() != 0; }
    float outputLevel() const noexcept                 { return level.load(); }

    juce::AudioProcessorValueTreeState apvts;
    dsff::PresetManager presets { apvts };

private:
    static constexpr int internalBlock = 512;

    struct UiNote { int note; float velocity; };
    void pushUiNote (int note, float velocity) noexcept;
    void trackNotes (const juce::MidiBuffer& midi) noexcept;

    std::atomic<float>* raw[dsff::kNumParams] {};
    dsff::SynthEngine synth;
    dsff::Effects effects;
    juce::AudioBuffer<float> work;
    juce::MidiBuffer blockMidi, incoming;
    double bpm = 120.0;

    juce::AbstractFifo uiFifo { 256 };
    UiNote uiNotes[256] {};
    std::array<std::atomic<uint8_t>, 128> activeNotes {};
    std::atomic<float> level { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DragonStringProcessor)
};
