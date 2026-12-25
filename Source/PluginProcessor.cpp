#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace dsff;

juce::AudioProcessorValueTreeState::ParameterLayout dsff::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    auto id = [] (int i) { return juce::ParameterID { paramIds[i], 1 }; };

    auto choice = [&] (int i, const char* name, const juce::StringArray& items, int def)
    {
        layout.add (std::make_unique<juce::AudioParameterChoice> (id (i), name, items, def));
    };
    auto add = [&] (int i, const char* name, float lo, float hi, float def, float centre = 0.0f)
    {
        juce::NormalisableRange<float> range (lo, hi);
        if (centre > 0.0f) range.setSkewForCentre (centre);
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            id (i), name, range, def,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (
                [] (float v, int) { return std::abs (v) >= 100.0f ? juce::String (juce::roundToInt (v)) : juce::String (v, 2); })));
    };

    // el orden debe coincidir con ParamIndex
    choice (pEngine, "Motor", engineNames(), 2);
    add (pAttack,   "Ataque (s)",    0.001f, 5.0f,  0.25f, 0.4f);
    add (pDecay,    "Decaimiento (s)", 0.01f, 5.0f, 0.8f, 0.7f);
    add (pSustain,  "Sostenido",     0.0f, 1.0f, 0.85f);
    add (pRelease,  "Relajacion (s)", 0.01f, 8.0f,  0.9f, 1.0f);
    add (pCutoff,   "Filtro Corte (Hz)", 40.0f, 20000.0f, 7500.0f, 1500.0f);
    add (pResonance,"Filtro Resonancia", 0.0f, 1.0f, 0.18f);
    choice (pFilterType, "Tipo de Filtro", filterTypeNames(), 0);
    choice (pVoiceMode,  "Modo de Voz", voiceModeNames(), 0);
    add (pDistFreq,  "Distorsion Frecuencia (Hz)", 400.0f, 16000.0f, 4000.0f, 3000.0f);
    add (pDistDepth, "Distorsion Profundidad", 0.0f, 1.0f, 0.25f);
    add (pDistMix,   "Distorsion Mezcla", 0.0f, 1.0f, 0.15f);
    add (pChorusRate,  "Chorus Frecuencia (Hz)", 0.05f, 8.0f, 0.6f, 1.0f);
    add (pChorusDepth, "Chorus Profundidad", 0.0f, 1.0f, 0.45f);
    add (pChorusMix,   "Chorus Mezcla", 0.0f, 1.0f, 0.4f);
    choice (pSyncLeft,  "Sync Delay Izquierda", syncNames(), 0);
    choice (pSyncRight, "Sync Delay Derecha", syncNames(), 0);
    add (pDelayTime,     "Delay Tiempo (s)", 0.02f, 2.0f, 0.38f, 0.4f);
    add (pDelayFeedback, "Delay Retroalimentacion", 0.0f, 0.95f, 0.3f);
    add (pDelayMix,      "Delay Mezcla", 0.0f, 1.0f, 0.15f);
    add (pRevSize,     "Reverb Tamano", 0.0f, 1.0f, 0.75f);
    add (pRevDamping,  "Reverb Damping", 0.0f, 1.0f, 0.45f);
    add (pRevSoftness, "Reverb Suavidad", 0.0f, 1.0f, 0.3f);
    add (pRevMix,      "Reverb Mezcla", 0.0f, 1.0f, 0.32f);
    add (pWidth,  "Amplitud Estereo", 0.0f, 2.0f, 1.25f);
    add (pPan,    "Pan", -1.0f, 1.0f, 0.0f);
    add (pVolume, "Volumen (dB)", -60.0f, 6.0f, -3.0f, -12.0f);
    return layout;
}

DragonStringProcessor::DragonStringProcessor()
    : juce::AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "DragonStringState", createParameterLayout())
{
    for (int i = 0; i < kNumParams; ++i)
        raw[i] = apvts.getRawParameterValue (paramIds[i]);
}

void DragonStringProcessor::prepareToPlay (double sampleRate, int)
{
    synth.prepare (sampleRate);
    effects.prepare (sampleRate, internalBlock);
    work.setSize (2, internalBlock);
    blockMidi.ensureSize (16384);
    incoming.ensureSize (16384);
    level.store (0.0f);
    for (auto& n : activeNotes) n.store (0);
}

void DragonStringProcessor::releaseResources() { reset(); }

void DragonStringProcessor::reset()
{
    synth.reset();
    effects.reset();
    for (auto& n : activeNotes) n.store (0);
}

bool DragonStringProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void DragonStringProcessor::pushUiNote (int note, float velocity) noexcept
{
    const auto scope = uiFifo.write (1);
    if (scope.blockSize1 > 0) uiNotes[scope.startIndex1] = { note, velocity };
}

void DragonStringProcessor::trackNotes (const juce::MidiBuffer& midi) noexcept
{
    for (const auto meta : midi)
    {
        if (meta.numBytes > 3) continue;
        const auto m = meta.getMessage();
        if (m.isNoteOn())        activeNotes[(size_t) m.getNoteNumber()].store (1);
        else if (m.isNoteOff())  activeNotes[(size_t) m.getNoteNumber()].store (0);
        else if (m.isAllNotesOff() || m.isAllSoundOff())
            for (auto& n : activeNotes) n.store (0);
    }
}

void DragonStringProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples();

    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
            if (auto t = pos->getBpm())
                bpm = *t;

    incoming.clear();
    {
        const auto scope = uiFifo.read (uiFifo.getNumReady());
        auto add = [this] (const UiNote& n)
        {
            incoming.addEvent (n.velocity > 0.0f ? juce::MidiMessage::noteOn (1, n.note, n.velocity)
                                                 : juce::MidiMessage::noteOff (1, n.note), 0);
        };
        for (int i = 0; i < scope.blockSize1; ++i) add (uiNotes[scope.startIndex1 + i]);
        for (int i = 0; i < scope.blockSize2; ++i) add (uiNotes[scope.startIndex2 + i]);
    }
    incoming.addEvents (midi, 0, total, 0);
    trackNotes (incoming);

    ParamSnapshot snapshot;
    for (int i = 0; i < kNumParams; ++i) snapshot.v[i] = raw[i]->load();

    float peak = 0.0f;
    // se procesa en trozos fijos: admite cualquier tamano de buffer sin reservar memoria
    for (int start = 0; start < total; start += internalBlock)
    {
        const int n = juce::jmin (internalBlock, total - start);
        blockMidi.clear();
        blockMidi.addEvents (incoming, start, n, -start);
        juce::AudioBuffer<float> view (work.getArrayOfWritePointers(), 2, n);
        view.clear();
        synth.render (view, blockMidi, snapshot);
        effects.process (view.getWritePointer (0), view.getWritePointer (1), n, snapshot, bpm);
        peak = juce::jmax (peak, view.getMagnitude (0, n));

        if (buffer.getNumChannels() > 1)
        {
            buffer.copyFrom (0, start, view, 0, 0, n);
            buffer.copyFrom (1, start, view, 1, 0, n);
        }
        else if (buffer.getNumChannels() == 1)
        {
            buffer.copyFrom (0, start, view, 0, 0, n);
            buffer.addFrom (0, start, view, 1, 0, n);
            buffer.applyGain (0, start, n, 0.5f);
        }
    }
    for (int c = 2; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, total);
    level.store (juce::jmax (peak, level.load() * 0.85f));
}

void DragonStringProcessor::setCurrentProgram (int index)
{
    // el host puede repetir el programa actual: no debe pisar las ediciones
    if (index >= 0 && index < PresetManager::numPresets && index != getCurrentProgram())
        presets.loadFactory (index);
}

const juce::String DragonStringProcessor::getProgramName (int index)
{
    return PresetManager::factory (index).name;
}

void DragonStringProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (const auto xml = presets.createState().createXml())
        copyXmlToBinary (*xml, destData);
}

void DragonStringProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (const auto xml = getXmlFromBinary (data, sizeInBytes))
        presets.restoreState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* DragonStringProcessor::createEditor()
{
    return new DragonStringEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DragonStringProcessor();
}
