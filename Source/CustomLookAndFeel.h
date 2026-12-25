#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// Aspecto propio: perillas negras con arco rojo, faders metalicos y menus oscuros.
class DragonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DragonLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float sliderPos,
                           float minPos, float maxPos, juce::Slider::SliderStyle, juce::Slider&) override;
    int getSliderThumbRadius (juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;

    static juce::Font boldFont (float height);
};
