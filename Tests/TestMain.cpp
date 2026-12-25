// Pruebas sin DAW: audio, presets, estado, frecuencias de muestreo y captura de la interfaz.
// Uso: DsffTests [carpeta_presets] [captura.png]
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include <chrono>
#include <cstdio>

using namespace dsff;
static int failures = 0;

static void check (bool ok, const juce::String& what)
{
    if (! ok) { ++failures; std::printf ("FALLO: %s\n", what.toRawUTF8()); }
}

struct Stats { double rms = 0; float peak = 0, maxStep = 0; bool finite = true; std::vector<float> data; };

static Stats render (DragonStringProcessor& p, double sr, int block, double seconds,
                     const std::vector<int>& notes, double noteOffAt)
{
    p.prepareToPlay (sr, block);
    Stats s;
    const int total = (int) (sr * seconds);
    float previous = 0;
    bool offSent = false;
    double sum = 0;
    for (int pos = 0; pos < total; pos += block)
    {
        juce::AudioBuffer<float> buffer (2, block);
        juce::MidiBuffer midi;
        if (pos == 0) for (int n : notes) midi.addEvent (juce::MidiMessage::noteOn (1, n, 0.85f), 0);
        if (! offSent && pos >= (int) (noteOffAt * sr))
        {
            for (int n : notes) midi.addEvent (juce::MidiMessage::noteOff (1, n), 0);
            offSent = true;
        }
        p.processBlock (buffer, midi);
        for (int i = 0; i < block; ++i)
        {
            const float l = buffer.getSample (0, i), r = buffer.getSample (1, i);
            s.finite = s.finite && std::isfinite (l) && std::isfinite (r);
            s.peak = juce::jmax (s.peak, std::abs (l), std::abs (r));
            s.maxStep = juce::jmax (s.maxStep, std::abs (l - previous));
            previous = l;
            sum += (double) l * l + (double) r * r;
            s.data.push_back (l);
        }
    }
    s.rms = std::sqrt (sum / (2.0 * (double) s.data.size()));
    return s;
}

static double difference (const Stats& a, const Stats& b)
{
    // compara la forma de la envolvente y el brillo, no solo muestra a muestra
    double diff = 0;
    const size_t win = 2048;
    for (size_t i = 0; i + win < std::min (a.data.size(), b.data.size()); i += win)
    {
        double ea = 0, eb = 0, ha = 0, hb = 0;
        for (size_t k = 1; k < win; ++k)
        {
            ea += std::abs (a.data[i + k]); eb += std::abs (b.data[i + k]);
            ha += std::abs (a.data[i + k] - a.data[i + k - 1]); hb += std::abs (b.data[i + k] - b.data[i + k - 1]);
        }
        diff += (std::abs (ea - eb) + 4.0 * std::abs (ha - hb)) / win;
    }
    return diff;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    DragonStringProcessor p;
    const std::vector<int> chord { 48, 55, 60, 64 };

    std::vector<Stats> all;
    for (int i = 0; i < PresetManager::numPresets; ++i)
    {
        p.presets.loadFactory (i);
        auto s = render (p, 48000, 256, 4.0, chord, 2.0);
        const auto name = p.getProgramName (i);
        std::printf ("%2d %-20s rms %.4f  pico %.3f  salto max %.3f\n", i + 1, name.toRawUTF8(), s.rms, s.peak, s.maxStep);
        check (s.finite, name + ": NaN/Inf");
        check (s.rms > 0.008, name + ": casi en silencio");
        check (s.peak <= 1.0f, name + ": satura");
        all.push_back (std::move (s));
    }
    double closest = 1e9;
    for (size_t a = 0; a < all.size(); ++a)
        for (size_t b = a + 1; b < all.size(); ++b)
            closest = std::min (closest, difference (all[a], all[b]));
    std::printf ("diferencia minima entre presets: %.3f\n", closest);
    check (closest > 0.05, "dos presets suenan practicamente igual");

    p.presets.loadFactory (0);
    for (double sr : { 22050.0, 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 })
        for (int block : { 1, 17, 64, 512, 4096 })
        {
            auto s = render (p, sr, block, 0.4, chord, 0.2);
            check (s.finite && s.rms > 0.001 && s.peak <= 1.0f, "sr " + juce::String (sr) + " bloque " + juce::String (block));
        }

    // los 10 motores, los 3 filtros y los 3 modos de voz
    auto set = [&p] (int param, float value)
    {
        auto* r = p.apvts.getParameter (paramIds[param]);
        r->setValueNotifyingHost (r->convertTo0to1 (value));
    };
    for (int e = 0; e < 10; ++e)
        for (int f = 0; f < 3; ++f)
            for (int m = 0; m < 3; ++m)
            {
                set (pEngine, (float) e); set (pFilterType, (float) f); set (pVoiceMode, (float) m);
                auto s = render (p, 44100, 128, 0.5, chord, 0.3);
                check (s.finite && s.rms > (f == 1 ? 0.00005 : 0.0005), "motor " + juce::String (e) + " filtro " + juce::String (f) + " voz " + juce::String (m));
            }

    // cada parametro debe cambiar el sonido
    p.presets.loadFactory (0);
    set (pDelayTime, 0.1f);
    auto base = render (p, 44100, 256, 1.5, chord, 0.7);
    for (int i = 0; i < kNumParams; ++i)
    {
        juce::MemoryBlock saved;
        p.getStateInformation (saved);
        auto* r = p.apvts.getParameter (paramIds[i]);
        r->setValueNotifyingHost (r->getValue() > 0.5f ? 0.05f : 0.95f);
        auto s = render (p, 44100, 256, 1.5, chord, 0.7);
        double d = 0;
        for (size_t k = 0; k < s.data.size(); ++k) d += std::abs (s.data[k] - base.data[k]);
        check (d / (double) s.data.size() > 1.0e-4, juce::String ("parametro sin efecto: ") + paramIds[i]);
        p.setStateInformation (saved.getData(), (int) saved.getSize());
    }

    // silencio tras soltar las notas
    p.presets.loadFactory (20);
    auto tail = render (p, 44100, 256, 8.0, chord, 0.5);
    float last = 0;
    for (size_t k = tail.data.size() - 4410; k < tail.data.size(); ++k) last = juce::jmax (last, std::abs (tail.data[k]));
    check (last < 0.001f, "la cola no se apaga");

    // mas notas que voces, pitch bend, rueda, sustain y CPU
    p.presets.loadFactory (29);
    p.prepareToPlay (48000, 128);
    const auto t0 = std::chrono::steady_clock::now();
    bool finite = true;
    for (int b = 0; b < 3750; ++b)   // 10 segundos
    {
        juce::AudioBuffer<float> buffer (2, 128);
        juce::MidiBuffer midi;
        if (b % 20 == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 30 + (b / 20) % 60, 0.9f), 3);
        if (b % 33 == 0) midi.addEvent (juce::MidiMessage::pitchWheel (1, (b * 97) % 16384), 5);
        if (b % 41 == 0) midi.addEvent (juce::MidiMessage::controllerEvent (1, 1, b % 128), 7);
        if (b % 700 == 0) midi.addEvent (juce::MidiMessage::controllerEvent (1, 64, b % 1400 == 0 ? 127 : 0), 9);
        p.processBlock (buffer, midi);
        finite = finite && std::isfinite (buffer.getMagnitude (0, 128));
    }
    const double cpu = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / 10.0;
    std::printf ("16 voces, preset 30: %.1f %% de un nucleo\n", cpu * 100.0);
    check (finite, "estres MIDI");
    check (cpu < 0.6, "consumo de CPU excesivo");

    // guardar y recuperar estado
    p.presets.loadFactory (6);
    set (pCutoff, 1234.0f);
    juce::MemoryBlock state;
    p.getStateInformation (state);
    DragonStringProcessor q;
    q.setStateInformation (state.getData(), (int) state.getSize());
    for (int i = 0; i < kNumParams; ++i)
        check (std::abs (q.apvts.getRawParameterValue (paramIds[i])->load()
                         - p.apvts.getRawParameterValue (paramIds[i])->load()) < 0.01f,
               juce::String ("estado no recuperado: ") + paramIds[i]);
    check (q.getCurrentProgram() == 6, "indice de preset no recuperado");
    q.setCurrentProgram (6);
    check (std::abs (q.apvts.getRawParameterValue ("cutoff")->load() - 1234.0f) < 1.0f, "el programa repetido piso la edicion");

    // exportar los presets de fabrica y releerlos
    if (argc > 1)
    {
        const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]);
        dir.createDirectory();
        for (int i = 0; i < PresetManager::numPresets; ++i)
        {
            p.presets.loadFactory (i);
            const auto file = dir.getChildFile (juce::String (i + 1).paddedLeft ('0', 2) + " " + p.getProgramName (i) + ".dspreset");
            check (p.presets.saveToFile (file), "guardar " + file.getFileName());
            check (q.presets.loadFromFile (file), "cargar " + file.getFileName());
            check (q.presets.currentName().endsWith (PresetManager::factory (i).name), "nombre " + file.getFileName());
        }
    }

    // captura de la interfaz con un acorde sonando
    if (argc > 2)
    {
        p.presets.loadFactory (0);
        p.prepareToPlay (48000, 4096);
        juce::AudioBuffer<float> buffer (2, 4096);
        juce::MidiBuffer midi;
        for (int n : { 48, 55, 60, 64 }) midi.addEvent (juce::MidiMessage::noteOn (1, n, 0.9f), 0);
        for (int i = 0; i < 12; ++i) { p.processBlock (buffer, midi); midi.clear(); }
        std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
        editor->setSize (DragonContent::designWidth, DragonContent::designHeight);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (300);
        const auto image = editor->createComponentSnapshot (editor->getLocalBounds());
        juce::File out = juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]);
        out.deleteFile();
        juce::FileOutputStream stream (out);
        check (juce::PNGImageFormat().writeImageToStream (image, stream), "captura");
    }

    std::printf (failures == 0 ? "TODAS LAS PRUEBAS CORRECTAS\n" : "%d PRUEBAS FALLIDAS\n", failures);
    return failures == 0 ? 0 : 1;
}
