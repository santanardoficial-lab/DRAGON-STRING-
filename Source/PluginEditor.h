#pragma once
#include "CustomLookAndFeel.h"
#include "PluginProcessor.h"

// Teclado MIDI visual (C0..B8). Se ilumina con el MIDI recibido y se puede tocar con el raton.
// Numeracion de octavas como FL Studio: C5 = nota MIDI 60.
class DragonKeyboard : public juce::Component
{
public:
    explicit DragonKeyboard (DragonStringProcessor& p) : processor (p) {}
    ~DragonKeyboard() override { release(); }

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void refresh();

private:
    static constexpr int firstNote = 0, lastNote = 107;
    juce::Rectangle<float> keyBounds (int note) const;
    int noteAt (juce::Point<float>) const;
    void press (const juce::MouseEvent&);
    void release();

    DragonStringProcessor& processor;
    std::array<bool, 128> shown {};
    int mouseNote = -1;
};

// Contenido dibujado siempre a 1570 x 1001; el editor lo escala.
class DragonContent : public juce::Component, private juce::Timer
{
public:
    static constexpr int designWidth = 1570, designHeight = 1001;

    explicit DragonContent (DragonStringProcessor&);
    ~DragonContent() override;

    void paint (juce::Graphics&) override;
    void refreshTexts();

private:
    void timerCallback() override;
    void addKnob (int param, int cx, int cy);
    void addSlider (juce::Slider&, int param);
    void addButton (juce::TextButton&, juce::Rectangle<int>, const juce::String&, std::function<void()>);
    void setChoice (int param, int index);
    int choiceValue (int param) const;
    void stepChoice (int param, int delta, int count);
    void showChoiceMenu (int param, const juce::StringArray&, juce::Component& target);
    void showPresetMenu();
    void stepPreset (int delta);
    void chooseFile (bool saving);

    DragonStringProcessor& processor;
    juce::Image background;
    DragonKeyboard keyboard;

    juce::OwnedArray<juce::Slider> sliders;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> attachments;

    juce::TextButton prevPreset, nextPreset, presetName, engineButton, openButton, saveButton;
    juce::TextButton filterUp, voiceDown, filterText, voiceText;
    juce::TextButton leftUp, leftDown, rightUp, rightDown;
    std::unique_ptr<juce::FileChooser> chooser;
    float meterLevel = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DragonContent)
};

class DragonStringEditor : public juce::AudioProcessorEditor
{
public:
    explicit DragonStringEditor (DragonStringProcessor&);
    ~DragonStringEditor() override;
    void resized() override;

private:
    DragonStringProcessor& processor;
    DragonLookAndFeel lookAndFeel;
    DragonContent content;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DragonStringEditor)
};
