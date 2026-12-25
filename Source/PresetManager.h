#pragma once
#include "Parameters.h"

namespace dsff
{
struct FactoryPreset
{
    const char* name;
    float values[kNumParams];
};

class PresetManager
{
public:
    static constexpr int numPresets = 30;

    explicit PresetManager (juce::AudioProcessorValueTreeState& state) : apvts (state) {}

    static const FactoryPreset& factory (int index) noexcept;

    void loadFactory (int index);
    int currentIndex() const noexcept { return index.load(); }
    juce::String currentName() const;

    // Estado completo (parametros + nombre) para el proyecto del DAW y archivos.
    juce::ValueTree createState() const;
    bool restoreState (const juce::ValueTree& tree);

    bool saveToFile (const juce::File& file);
    bool loadFromFile (const juce::File& file);

    static constexpr const char* fileExtension = ".dspreset";

private:
    juce::AudioProcessorValueTreeState& apvts;
    std::atomic<int> index { 0 };       // -1 = preset de usuario
    juce::String userName;
    mutable juce::CriticalSection nameLock;
};
}
