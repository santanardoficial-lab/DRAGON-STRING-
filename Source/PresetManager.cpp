#include "PresetManager.h"

namespace dsff
{
const FactoryPreset& PresetManager::factory (int i) noexcept
{
    // engine, A, D, S, R | cutoff, res, tipo, voz | dist frec, prof, mezcla |
    // chorus frec, prof, mezcla | sync L, R | delay t, fb, mezcla |
    // reverb tam, damp, suav, mezcla | amplitud, pan, volumen dB
    static const FactoryPreset presets[numPresets] = {
        { "Dragon Strings", { 2.0f, 0.25f, 0.8f, 0.85f, 0.9f, 7500.0f, 0.18f, 0.0f, 0.0f, 4000.0f, 0.25f, 0.15f, 0.6f, 0.45f, 0.4f, 0.0f, 0.0f, 0.38f, 0.3f, 0.15f, 0.75f, 0.45f, 0.3f, 0.32f, 1.25f, 0.0f, -3.0f } },
        { "Fast Fire", { 5.0f, 0.004f, 0.18f, 0.6f, 0.12f, 6200.0f, 0.42f, 0.0f, 0.0f, 5500.0f, 0.6f, 0.45f, 1.8f, 0.3f, 0.2f, 3.0f, 6.0f, 0.25f, 0.35f, 0.22f, 0.35f, 0.55f, 0.2f, 0.14f, 1.1f, 0.0f, -5.0f } },
        { "Dark Dragon", { 4.0f, 0.45f, 1.2f, 0.8f, 1.6f, 1900.0f, 0.35f, 0.0f, 0.0f, 1800.0f, 0.45f, 0.3f, 0.3f, 0.55f, 0.35f, 9.0f, 11.0f, 0.5f, 0.45f, 0.2f, 0.85f, 0.75f, 0.6f, 0.4f, 1.35f, 0.0f, -2.0f } },
        { "Epic Strings", { 8.0f, 0.18f, 0.9f, 0.9f, 1.2f, 9000.0f, 0.12f, 0.0f, 0.0f, 8000.0f, 0.1f, 0.05f, 0.5f, 0.4f, 0.35f, 0.0f, 0.0f, 0.42f, 0.25f, 0.12f, 0.86f, 0.35f, 0.2f, 0.42f, 1.45f, 0.0f, -3.0f } },
        { "Fire Orchestra", { 8.0f, 0.06f, 0.5f, 0.85f, 0.7f, 11000.0f, 0.2f, 0.0f, 0.0f, 6000.0f, 0.35f, 0.25f, 0.9f, 0.35f, 0.3f, 0.0f, 0.0f, 0.3f, 0.2f, 0.08f, 0.8f, 0.4f, 0.25f, 0.35f, 1.6f, 0.0f, -4.0f } },
        { "Monster Strings", { 8.0f, 0.12f, 1.0f, 0.9f, 1.0f, 3200.0f, 0.48f, 0.0f, 0.0f, 2500.0f, 0.75f, 0.6f, 0.4f, 0.6f, 0.45f, 6.0f, 8.0f, 0.4f, 0.35f, 0.18f, 0.7f, 0.5f, 0.4f, 0.28f, 1.5f, 0.0f, -5.0f } },
        { "Dragon Lead", { 5.0f, 0.01f, 0.3f, 0.8f, 0.25f, 7000.0f, 0.45f, 0.0f, 2.0f, 7000.0f, 0.45f, 0.35f, 4.5f, 0.2f, 0.2f, 8.0f, 9.0f, 0.35f, 0.4f, 0.28f, 0.5f, 0.45f, 0.25f, 0.2f, 1.0f, 0.0f, -5.0f } },
        { "Crystal Strings", { 7.0f, 0.02f, 1.5f, 0.55f, 2.2f, 16000.0f, 0.1f, 0.0f, 0.0f, 12000.0f, 0.0f, 0.0f, 1.2f, 0.35f, 0.45f, 8.0f, 6.0f, 0.33f, 0.45f, 0.3f, 0.9f, 0.15f, 0.05f, 0.45f, 1.55f, 0.0f, -3.0f } },
        { "Black Flame", { 4.0f, 0.008f, 0.6f, 0.7f, 0.6f, 2600.0f, 0.6f, 0.0f, 1.0f, 3000.0f, 0.8f, 0.7f, 0.2f, 0.25f, 0.15f, 6.0f, 6.0f, 0.3f, 0.3f, 0.15f, 0.6f, 0.65f, 0.5f, 0.22f, 0.9f, 0.0f, -6.0f } },
        { "Fantasy Pad", { 7.0f, 1.4f, 2.0f, 0.85f, 3.2f, 6800.0f, 0.22f, 0.0f, 0.0f, 9000.0f, 0.05f, 0.0f, 0.25f, 0.75f, 0.6f, 11.0f, 12.0f, 0.6f, 0.5f, 0.28f, 0.92f, 0.3f, 0.35f, 0.55f, 1.7f, 0.0f, -2.0f } },
        { "Super Strings", { 0.0f, 0.08f, 0.6f, 0.9f, 0.8f, 12000.0f, 0.15f, 0.0f, 0.0f, 9000.0f, 0.15f, 0.1f, 1.1f, 0.65f, 0.7f, 0.0f, 0.0f, 0.28f, 0.2f, 0.1f, 0.65f, 0.4f, 0.2f, 0.25f, 1.8f, 0.0f, -4.0f } },
        { "Cinematic Fire", { 2.0f, 0.7f, 1.5f, 0.9f, 2.4f, 5200.0f, 0.3f, 0.0f, 0.0f, 3500.0f, 0.4f, 0.28f, 0.45f, 0.5f, 0.35f, 9.0f, 12.0f, 0.55f, 0.42f, 0.22f, 0.95f, 0.4f, 0.3f, 0.48f, 1.5f, 0.0f, -3.0f } },
        { "Magic Dragon", { 9.0f, 0.03f, 1.1f, 0.5f, 1.8f, 9500.0f, 0.38f, 0.0f, 0.0f, 8000.0f, 0.2f, 0.12f, 3.2f, 0.55f, 0.55f, 8.0f, 8.0f, 0.38f, 0.55f, 0.35f, 0.82f, 0.25f, 0.2f, 0.38f, 1.6f, 0.0f, -3.0f } },
        { "Warm Strings", { 3.0f, 0.35f, 1.0f, 0.9f, 1.1f, 4200.0f, 0.08f, 0.0f, 0.0f, 3000.0f, 0.12f, 0.1f, 0.55f, 0.35f, 0.35f, 0.0f, 0.0f, 0.35f, 0.2f, 0.05f, 0.68f, 0.6f, 0.5f, 0.28f, 1.2f, 0.0f, -1.0f } },
        { "Dark Strings", { 4.0f, 0.55f, 1.4f, 0.85f, 1.4f, 1400.0f, 0.12f, 0.0f, 0.0f, 1500.0f, 0.1f, 0.08f, 0.35f, 0.3f, 0.25f, 0.0f, 0.0f, 0.45f, 0.25f, 0.08f, 0.8f, 0.8f, 0.75f, 0.35f, 1.15f, 0.0f, 0.0f } },
        { "Burning Lead", { 5.0f, 0.006f, 0.4f, 0.75f, 0.18f, 9500.0f, 0.55f, 0.0f, 1.0f, 9000.0f, 0.85f, 0.65f, 5.5f, 0.15f, 0.15f, 6.0f, 9.0f, 0.28f, 0.38f, 0.24f, 0.45f, 0.5f, 0.2f, 0.16f, 1.05f, 0.0f, -7.0f } },
        { "Fire Pad", { 6.0f, 1.1f, 1.8f, 0.8f, 2.8f, 3600.0f, 0.4f, 0.0f, 0.0f, 4000.0f, 0.35f, 0.22f, 0.7f, 0.7f, 0.55f, 12.0f, 9.0f, 0.55f, 0.48f, 0.25f, 0.9f, 0.45f, 0.3f, 0.5f, 1.75f, 0.0f, -3.0f } },
        { "Dragon Atmosphere", { 6.0f, 2.5f, 3.0f, 0.75f, 5.0f, 1500.0f, 0.55f, 2.0f, 0.0f, 2500.0f, 0.2f, 0.15f, 0.12f, 0.9f, 0.7f, 12.0f, 13.0f, 0.75f, 0.65f, 0.4f, 0.97f, 0.35f, 0.45f, 0.7f, 1.9f, 0.0f, 0.0f } },
        { "Epic Hybrid", { 9.0f, 0.015f, 0.8f, 0.75f, 0.9f, 8200.0f, 0.28f, 0.0f, 0.0f, 6500.0f, 0.4f, 0.3f, 0.8f, 0.4f, 0.35f, 6.0f, 8.0f, 0.32f, 0.32f, 0.18f, 0.78f, 0.4f, 0.25f, 0.3f, 1.4f, 0.0f, -3.0f } },
        { "Monster Lead", { 5.0f, 0.02f, 0.5f, 0.9f, 0.35f, 2800.0f, 0.65f, 0.0f, 2.0f, 2200.0f, 0.95f, 0.85f, 0.9f, 0.45f, 0.3f, 9.0f, 9.0f, 0.45f, 0.3f, 0.18f, 0.55f, 0.6f, 0.35f, 0.18f, 1.0f, 0.0f, -7.0f } },
        { "String Attack", { 1.0f, 0.002f, 0.25f, 0.35f, 0.15f, 11000.0f, 0.3f, 0.0f, 0.0f, 7500.0f, 0.3f, 0.2f, 1.5f, 0.25f, 0.25f, 3.0f, 5.0f, 0.18f, 0.25f, 0.15f, 0.35f, 0.4f, 0.1f, 0.15f, 1.3f, 0.0f, 1.0f } },
        { "Dragon Dream", { 7.0f, 0.8f, 2.5f, 0.7f, 4.0f, 4800.0f, 0.18f, 0.0f, 0.0f, 5000.0f, 0.0f, 0.0f, 0.18f, 0.85f, 0.75f, 13.0f, 12.0f, 0.7f, 0.58f, 0.38f, 0.94f, 0.55f, 0.55f, 0.62f, 1.65f, 0.0f, -1.0f } },
        { "Fire Storm", { 6.0f, 0.05f, 0.7f, 0.8f, 1.3f, 2200.0f, 0.7f, 2.0f, 0.0f, 5000.0f, 0.7f, 0.55f, 6.5f, 0.8f, 0.65f, 4.0f, 7.0f, 0.22f, 0.62f, 0.35f, 0.72f, 0.2f, 0.1f, 0.34f, 1.85f, 0.0f, -2.0f } },
        { "Mystic Strings", { 3.0f, 0.6f, 1.6f, 0.75f, 2.0f, 900.0f, 0.45f, 1.0f, 0.0f, 6000.0f, 0.15f, 0.1f, 0.28f, 0.65f, 0.5f, 10.0f, 8.0f, 0.48f, 0.52f, 0.32f, 0.88f, 0.5f, 0.4f, 0.46f, 1.55f, 0.0f, -1.0f } },
        { "Powerful Strings", { 0.0f, 0.015f, 0.4f, 0.95f, 0.5f, 14000.0f, 0.25f, 0.0f, 0.0f, 10000.0f, 0.5f, 0.35f, 0.75f, 0.45f, 0.4f, 0.0f, 0.0f, 0.25f, 0.2f, 0.1f, 0.55f, 0.3f, 0.1f, 0.18f, 1.55f, 0.0f, -5.0f } },
        { "Dragon Night", { 2.0f, 0.9f, 2.0f, 0.8f, 3.0f, 2400.0f, 0.26f, 0.0f, 0.0f, 2000.0f, 0.22f, 0.15f, 0.22f, 0.6f, 0.45f, 12.0f, 11.0f, 0.62f, 0.5f, 0.3f, 0.91f, 0.65f, 0.6f, 0.52f, 1.4f, 0.0f, -1.0f } },
        { "Ultra String", { 8.0f, 0.04f, 0.5f, 1.0f, 0.6f, 18000.0f, 0.1f, 0.0f, 0.0f, 14000.0f, 0.2f, 0.18f, 2.2f, 0.5f, 0.8f, 1.0f, 3.0f, 0.12f, 0.3f, 0.2f, 0.62f, 0.25f, 0.05f, 0.24f, 2.0f, 0.0f, -4.0f } },
        { "Fire Blade", { 9.0f, 0.001f, 0.12f, 0.2f, 0.1f, 1100.0f, 0.4f, 1.0f, 1.0f, 12000.0f, 0.65f, 0.5f, 3.8f, 0.1f, 0.1f, 3.0f, 4.0f, 0.15f, 0.45f, 0.3f, 0.3f, 0.3f, 0.05f, 0.12f, 1.2f, 0.0f, 2.0f } },
        { "Fantasy Orchestra", { 7.0f, 0.2f, 1.2f, 0.85f, 1.7f, 10500.0f, 0.14f, 0.0f, 0.0f, 7000.0f, 0.08f, 0.05f, 0.65f, 0.4f, 0.4f, 9.0f, 6.0f, 0.4f, 0.3f, 0.16f, 0.87f, 0.35f, 0.3f, 0.44f, 1.65f, 0.0f, -2.0f } },
        { "Dragon Final Boss", { 8.0f, 0.1f, 1.3f, 0.95f, 2.2f, 6000.0f, 0.52f, 0.0f, 0.0f, 4500.0f, 0.7f, 0.5f, 0.5f, 0.7f, 0.5f, 8.0f, 9.0f, 0.46f, 0.5f, 0.28f, 0.96f, 0.3f, 0.25f, 0.46f, 1.95f, 0.0f, -6.0f } }
    };
    return presets[juce::jlimit (0, numPresets - 1, i)];
}

void PresetManager::loadFactory (int i)
{
    i = juce::jlimit (0, numPresets - 1, i);
    const auto& preset = factory (i);
    for (int p = 0; p < kNumParams; ++p)
        if (auto* param = apvts.getParameter (paramIds[p]))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (preset.values[p]));
            param->endChangeGesture();
        }
    index.store (i);
}

juce::String PresetManager::currentName() const
{
    const int i = index.load();
    if (i >= 0) return factory (i).name;
    const juce::ScopedLock sl (nameLock);
    return userName;
}

juce::ValueTree PresetManager::createState() const
{
    auto tree = apvts.copyState();
    tree.setProperty ("presetIndex", index.load(), nullptr);
    tree.setProperty ("presetName", currentName(), nullptr);
    return tree;
}

bool PresetManager::restoreState (const juce::ValueTree& tree)
{
    if (! tree.isValid() || ! tree.hasType (apvts.state.getType()))
        return false;
    {
        const juce::ScopedLock sl (nameLock);
        userName = tree.getProperty ("presetName", "Usuario").toString();
    }
    index.store (juce::jlimit (-1, numPresets - 1, (int) tree.getProperty ("presetIndex", -1)));
    apvts.replaceState (tree.createCopy());
    return true;
}

bool PresetManager::saveToFile (const juce::File& file)
{
    const auto target = file.withFileExtension (fileExtension);
    auto tree = createState();
    tree.setProperty ("presetIndex", -1, nullptr);
    tree.setProperty ("presetName", target.getFileNameWithoutExtension(), nullptr);
    const auto xml = tree.createXml();
    if (xml == nullptr || ! xml->writeTo (target))
        return false;
    {
        const juce::ScopedLock sl (nameLock);
        userName = target.getFileNameWithoutExtension();
    }
    index.store (-1);
    return true;
}

bool PresetManager::loadFromFile (const juce::File& file)
{
    if (! file.existsAsFile() || file.getSize() > 1024 * 1024)
        return false;
    const auto xml = juce::parseXML (file);
    return xml != nullptr && restoreState (juce::ValueTree::fromXml (*xml));
}
}
