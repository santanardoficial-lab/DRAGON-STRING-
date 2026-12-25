#include "PluginEditor.h"
#include <BinaryData.h>

using namespace dsff;

//==============================================================================
namespace
{
    bool isBlack (int note)
    {
        const int n = note % 12;
        return n == 1 || n == 3 || n == 6 || n == 8 || n == 10;
    }
    int whiteKeysBefore (int note)
    {
        static const int table[12] = { 0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6 };
        return (note / 12) * 7 + table[note % 12];
    }
}

juce::Rectangle<float> DragonKeyboard::keyBounds (int note) const
{
    const float whiteW = (float) getWidth() / (float) whiteKeysBefore (lastNote + 1);
    const float h = (float) getHeight();
    const float x = (float) whiteKeysBefore (note) * whiteW;
    if (isBlack (note))
        return { x - whiteW * 0.32f, 0.0f, whiteW * 0.64f, h * 0.64f };
    return { x, 0.0f, whiteW, h };
}

int DragonKeyboard::noteAt (juce::Point<float> p) const
{
    for (int pass = 0; pass < 2; ++pass)             // primero las negras
        for (int n = firstNote; n <= lastNote; ++n)
            if (isBlack (n) == (pass == 0) && keyBounds (n).contains (p))
                return n;
    return -1;
}

void DragonKeyboard::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff080607));
    for (int pass = 0; pass < 2; ++pass)
        for (int n = firstNote; n <= lastNote; ++n)
        {
            const bool black = isBlack (n);
            if (black != (pass == 1)) continue;
            auto r = keyBounds (n);
            const bool on = shown[(size_t) n];

            const auto top = on ? juce::Colour (0xffff7a30) : juce::Colour (black ? 0xff050505 : 0xffd9d9dc);
            const auto bottom = on ? juce::Colour (0xffe00a0a) : juce::Colour (black ? 0xff38373a : 0xffffffff);
            g.setGradientFill (juce::ColourGradient (top, r.getX(), r.getY(), bottom, r.getX(), r.getBottom(), false));
            g.fillRoundedRectangle (r.reduced (black ? 0.0f : 0.8f, 0.0f), 2.0f);
            if (black)
            {
                g.setColour (juce::Colour (on ? 0xffffd0a0 : 0xff6a686c));
                g.fillRect (r.reduced (3.0f, 0.0f).removeFromBottom (7.0f).removeFromTop (2.0f));
            }
            else if (n % 12 == 0 && n >= 12 && n <= 96)
            {
                g.setColour (juce::Colours::black);
                g.setFont (DragonLookAndFeel::boldFont (13.0f));
                g.drawText ("C" + juce::String (n / 12), r.expanded (4.0f, 0.0f).removeFromBottom (22.0f),
                            juce::Justification::centred, false);
            }
        }
}

void DragonKeyboard::press (const juce::MouseEvent& e)
{
    const int note = noteAt (e.position);
    if (note == mouseNote) return;
    release();
    if (note >= 0)
    {
        mouseNote = note;
        const float velocity = juce::jlimit (0.3f, 1.0f, e.position.y / (float) getHeight());
        processor.uiNoteOn (note, velocity);
    }
}

void DragonKeyboard::release()
{
    if (mouseNote >= 0) processor.uiNoteOff (mouseNote);
    mouseNote = -1;
}

void DragonKeyboard::mouseDown (const juce::MouseEvent& e) { press (e); }
void DragonKeyboard::mouseDrag (const juce::MouseEvent& e) { press (e); }
void DragonKeyboard::mouseUp (const juce::MouseEvent&)     { release(); }

void DragonKeyboard::refresh()
{
    bool changed = false;
    for (int n = firstNote; n <= lastNote; ++n)
    {
        const bool on = processor.isNoteActive (n) || n == mouseNote;
        changed = changed || on != shown[(size_t) n];
        shown[(size_t) n] = on;
    }
    if (changed) repaint();
}

//==============================================================================
DragonContent::DragonContent (DragonStringProcessor& p) : processor (p), keyboard (p)
{
    background = juce::ImageCache::getFromMemory (BinaryData::background_png, BinaryData::background_pngSize);
    setOpaque (true);
    setSize (designWidth, designHeight);

    // perillas (posiciones de la imagen de referencia)
    addKnob (pDistFreq, 161, 335);    addKnob (pDistDepth, 313, 335);   addKnob (pDistMix, 461, 335);
    addKnob (pChorusRate, 161, 559);  addKnob (pChorusDepth, 313, 559); addKnob (pChorusMix, 461, 559);
    addKnob (pDelayTime, 1115, 334);  addKnob (pDelayFeedback, 1263, 334); addKnob (pDelayMix, 1410, 334);
    addKnob (pRevSize, 1114, 547);    addKnob (pRevDamping, 1263, 547); addKnob (pRevSoftness, 1411, 547);
    addKnob (pRevMix, 1114, 690);     addKnob (pPan, 1263, 690);        addKnob (pVolume, 1411, 690);
    addKnob (pCutoff, 672, 685);

    // faders ADSR
    const int faderX[4] = { 640, 731, 823, 914 };
    const int adsr[4] = { pAttack, pDecay, pSustain, pRelease };
    for (int i = 0; i < 4; ++i)
    {
        auto* s = sliders.add (new juce::Slider (juce::Slider::LinearVertical, juce::Slider::NoTextBox));
        s->setBounds (faderX[i] - 18, 297 - 3, 36, 213 + 6);
        addSlider (*s, adsr[i]);
    }

    // mini deslizadores
    const int miniParam[2] = { pResonance, pWidth };
    for (int i = 0; i < 2; ++i)
    {
        auto* s = sliders.add (new juce::Slider (juce::Slider::LinearHorizontal, juce::Slider::NoTextBox));
        s->setBounds (i == 0 ? 682 : 870, 570, 100, 24);
        addSlider (*s, miniParam[i]);
    }

    addButton (prevPreset, { 578, 186, 54, 42 }, {}, [this] { stepPreset (-1); });
    addButton (nextPreset, { 940, 186, 54, 42 }, {}, [this] { stepPreset (1); });
    addButton (presetName, { 654, 186, 264, 42 }, {}, [this] { showPresetMenu(); });
    presetName.getProperties().set ("fontHeight", 25.0f);

    addButton (engineButton, { 650, 242, 270, 31 }, {},
               [this] { showChoiceMenu (pEngine, engineNames(), engineButton); });
    engineButton.getProperties().set ("framed", true);
    engineButton.getProperties().set ("fontHeight", 17.0f);

    addButton (openButton, { 448, 192, 52, 28 }, "ABRIR", [this] { chooseFile (false); });
    addButton (saveButton, { 503, 192, 66, 28 }, "GUARDAR", [this] { chooseFile (true); });
    for (auto* b : { &openButton, &saveButton })
    {
        b->getProperties().set ("framed", true);
        b->getProperties().set ("fontHeight", 12.0f);
    }

    addButton (filterUp, { 914, 653, 38, 38 }, {}, [this] { stepChoice (pFilterType, 1, 3); });
    addButton (voiceDown, { 914, 703, 38, 38 }, {}, [this] { stepChoice (pVoiceMode, 1, 3); });
    addButton (filterText, { 738, 652, 170, 42 }, {},
               [this] { showChoiceMenu (pFilterType, filterTypeNames(), filterText); });
    addButton (voiceText, { 738, 700, 170, 42 }, {},
               [this] { showChoiceMenu (pVoiceMode, voiceModeNames(), voiceText); });

    addButton (leftUp,    { 237, 739, 48, 25 }, {}, [this] { stepChoice (pSyncLeft, 1, 14); });
    addButton (leftDown,  { 237, 765, 48, 25 }, {}, [this] { stepChoice (pSyncLeft, -1, 14); });
    addButton (rightUp,   { 328, 739, 48, 25 }, {}, [this] { stepChoice (pSyncRight, 1, 14); });
    addButton (rightDown, { 328, 765, 48, 25 }, {}, [this] { stepChoice (pSyncRight, -1, 14); });

    addAndMakeVisible (keyboard);
    keyboard.setBounds (29, 824, 1509, 130);

    refreshTexts();
    startTimerHz (30);
}

DragonContent::~DragonContent() { stopTimer(); }

void DragonContent::addSlider (juce::Slider& s, int param)
{
    addAndMakeVisible (s);
    attachments.add (new juce::AudioProcessorValueTreeState::SliderAttachment (processor.apvts, paramIds[param], s));
    if (auto* rp = processor.apvts.getParameter (paramIds[param]))
    {
        s.setDoubleClickReturnValue (true, rp->convertFrom0to1 (rp->getDefaultValue()));
        s.textFromValueFunction = [rp] (double v)
        {
            return rp->getName (64) + ": " + rp->getText (rp->convertTo0to1 ((float) v), 16);
        };
    }
    s.setPopupDisplayEnabled (true, true, this);
}

void DragonContent::addKnob (int param, int cx, int cy)
{
    auto* s = sliders.add (new juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox));
    s->setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    s->setMouseDragSensitivity (220);
    s->setBounds (cx - 51, cy - 51, 102, 102);
    addSlider (*s, param);
}

void DragonContent::addButton (juce::TextButton& b, juce::Rectangle<int> area, const juce::String& text,
                               std::function<void()> action)
{
    b.setButtonText (text);
    b.onClick = std::move (action);
    b.setBounds (area);
    addAndMakeVisible (b);
}

int DragonContent::choiceValue (int param) const
{
    return juce::roundToInt (processor.apvts.getRawParameterValue (paramIds[param])->load());
}

void DragonContent::setChoice (int param, int index)
{
    if (auto* p = processor.apvts.getParameter (paramIds[param]))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 ((float) index));
        p->endChangeGesture();
    }
    refreshTexts();
}

void DragonContent::stepChoice (int param, int delta, int count)
{
    setChoice (param, (choiceValue (param) + delta + count) % count);
}

void DragonContent::showChoiceMenu (int param, const juce::StringArray& items, juce::Component& target)
{
    juce::PopupMenu menu;
    menu.setLookAndFeel (&getLookAndFeel());
    for (int i = 0; i < items.size(); ++i)
        menu.addItem (i + 1, items[i], true, i == choiceValue (param));
    juce::Component::SafePointer<DragonContent> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (target).withParentComponent (getParentComponent()),
                        [safe, param] (int r) { if (safe != nullptr && r > 0) safe->setChoice (param, r - 1); });
}

void DragonContent::showPresetMenu()
{
    juce::PopupMenu menu;
    menu.setLookAndFeel (&getLookAndFeel());
    for (int i = 0; i < PresetManager::numPresets; ++i)
    {
        if (i == 15) menu.addColumnBreak();
        menu.addItem (i + 1, juce::String (i + 1) + ". " + PresetManager::factory (i).name, true,
                      i == processor.presets.currentIndex());
    }
    juce::Component::SafePointer<DragonContent> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (presetName).withParentComponent (getParentComponent()),
                        [safe] (int r)
                        {
                            if (safe != nullptr && r > 0)
                            {
                                safe->processor.presets.loadFactory (r - 1);
                                safe->processor.updateHostDisplay (juce::AudioProcessor::ChangeDetails().withProgramChanged (true));
                                safe->refreshTexts();
                            }
                        });
}

void DragonContent::stepPreset (int delta)
{
    const int count = PresetManager::numPresets;
    const int current = processor.presets.currentIndex();
    const int next = current < 0 ? (delta > 0 ? 0 : count - 1) : (current + delta + count) % count;
    processor.presets.loadFactory (next);
    processor.updateHostDisplay (juce::AudioProcessor::ChangeDetails().withProgramChanged (true));
    refreshTexts();
}

void DragonContent::chooseFile (bool saving)
{
    const auto folder = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
    chooser = std::make_unique<juce::FileChooser> (saving ? "Guardar preset" : "Abrir preset",
                                                   folder, "*.dspreset");
    const int chooserFlags = juce::FileBrowserComponent::canSelectFiles
                    | (saving ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting
                              : juce::FileBrowserComponent::openMode);
    juce::Component::SafePointer<DragonContent> safe (this);
    chooser->launchAsync (chooserFlags, [safe, saving] (const juce::FileChooser& fc)
    {
        const auto file = fc.getResult();
        if (safe == nullptr || file == juce::File()) return;
        const bool ok = saving ? safe->processor.presets.saveToFile (file)
                               : safe->processor.presets.loadFromFile (file);
        if (! ok)
            juce::NativeMessageBox::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Dragon String",
                                                         saving ? "No se pudo guardar el preset."
                                                                : "El archivo no es un preset valido.");
        safe->refreshTexts();
    });
}

void DragonContent::refreshTexts()
{
    presetName.setButtonText (processor.presets.currentName().toUpperCase());
    engineButton.setButtonText (engineNames()[choiceValue (pEngine)].toUpperCase());
    filterText.setButtonText (filterTypeNames()[choiceValue (pFilterType)].toUpperCase());
    voiceText.setButtonText ("VOZ: " + voiceModeNames()[choiceValue (pVoiceMode)].toUpperCase());
    repaint (130, 745, 360, 40);
}

void DragonContent::timerCallback()
{
    keyboard.refresh();
    refreshTexts();

    const float db = juce::Decibels::gainToDecibels (processor.outputLevel(), -48.0f);
    const float target = juce::jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f);
    if (std::abs (target - meterLevel) > 0.005f)
    {
        meterLevel = target;
        repaint (600, 290, 360, 260);
    }
}

void DragonContent::paint (juce::Graphics& g)
{
    g.drawImageAt (background, 0, 0);

    // medidores: apaga los segmentos por encima del nivel actual
    const int columns[8] = { 606, 659, 698, 750, 789, 841, 880, 934 };
    const float top = 296.0f, bottom = 543.0f;
    const float unlit = (bottom - top) * (1.0f - meterLevel);
    g.setColour (juce::Colour (0xc4000000));
    for (int x : columns)
        g.fillRect ((float) x, top, x == 934 ? 17.0f : 16.0f, unlit);

    g.setColour (juce::Colours::white);
    auto text = [&g] (const juce::String& s, int cx, int cy, int w, float h)
    {
        g.setFont (DragonLookAndFeel::boldFont (h));
        g.drawFittedText (s, cx - w / 2, cy - 11, w, 22, juce::Justification::centred, 1, 0.75f);
    };

    for (int y : { 397, 621 })
    {
        text ("FRECUENCIA", 161, y, 130, 18);
        text ("PROFUNDIDAD", 313, y, 142, 18);
        text ("MEZCLA", 461, y, 120, 18);
    }
    text ("TIEMPO", 1115, 396, 130, 18);
    text (juce::String::fromUTF8 ("RETROALIMENTACI\xc3\x93N"), 1263, 396, 160, 17);
    text ("MEZCLA", 1410, 396, 120, 18);
    text (juce::String::fromUTF8 ("TAMA\xc3\x91O"), 1114, 609, 130, 18);
    text ("DAMPING", 1263, 609, 130, 18);
    text ("SUAVIDAD", 1411, 609, 130, 18);
    text ("MEZCLA", 1114, 753, 130, 18);
    text ("PAN", 1263, 753, 100, 18);
    text ("VOLUMEN", 1411, 753, 130, 18);
    text ("CORTE", 672, 752, 100, 18);

    text ("IZQ. " + syncNames()[choiceValue (pSyncLeft)].toUpperCase(), 184, 765, 104, 17);
    text ("DER. " + syncNames()[choiceValue (pSyncRight)].toUpperCase(), 431, 765, 104, 17);

    // rotulos de los faders y mini deslizadores
    g.setColour (juce::Colours::black);
    const char* letters[4] = { "A", "D", "S", "R" };
    const int faderX[4] = { 640, 731, 823, 914 };
    for (int i = 0; i < 4; ++i) text (letters[i], faderX[i], 530, 30, 20);
    g.setColour (juce::Colours::white);
    text ("RESONANCIA", 637, 582, 86, 13);
    text ("AMPLITUD", 830, 582, 76, 13);
}

//==============================================================================
DragonStringEditor::DragonStringEditor (DragonStringProcessor& p)
    : juce::AudioProcessorEditor (p), processor (p), content (p)
{
    setLookAndFeel (&lookAndFeel);
    addAndMakeVisible (content);

    const int w = DragonContent::designWidth, h = DragonContent::designHeight;
    const float scale = juce::jlimit (0.5f, 1.25f, (float) processor.apvts.state.getProperty ("uiScale", 0.72f));
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) w / h);
    setResizeLimits (w / 2, h / 2, w * 5 / 4, h * 5 / 4);
    setSize (juce::roundToInt (w * scale), juce::roundToInt (h * scale));
}

DragonStringEditor::~DragonStringEditor() { setLookAndFeel (nullptr); }

void DragonStringEditor::resized()
{
    const float scale = (float) getWidth() / (float) DragonContent::designWidth;
    content.setTransform (juce::AffineTransform::scale (scale));
    processor.apvts.state.setProperty ("uiScale", scale, nullptr);
}
