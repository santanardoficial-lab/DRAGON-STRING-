#include "CustomLookAndFeel.h"

DragonLookAndFeel::DragonLookAndFeel()
{
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff0d0b0c));
    setColour (juce::PopupMenu::textColourId, juce::Colours::white);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xffb00d12));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::BubbleComponent::backgroundColourId, juce::Colour (0xff0d0b0c));
    setColour (juce::BubbleComponent::outlineColourId, juce::Colour (0xffe01b1b));
    setColour (juce::TooltipWindow::textColourId, juce::Colours::white);
}

juce::Font DragonLookAndFeel::boldFont (float height)
{
    return juce::Font (juce::FontOptions (height, juce::Font::bold));
}

void DragonLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                          float startAngle, float endAngle, juce::Slider& slider)
{
    const auto area = juce::Rectangle<int> (x, y, w, h).toFloat();
    const auto c = area.getCentre();
    const float R = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
    const float angle = startAngle + pos * (endAngle - startAngle);
    auto circle = [&] (float r) { return juce::Rectangle<float> (r * 2, r * 2).withCentre (c); };

    // base
    g.setColour (juce::Colour (0xff050304));
    g.fillEllipse (circle (R));
    g.setColour (juce::Colour (0x55ff1010));
    g.drawEllipse (circle (R - 1.0f), 2.0f);

    // arco de fondo y arco encendido
    const float arcR = R * 0.83f;
    juce::Path back, lit;
    back.addCentredArc (c.x, c.y, arcR, arcR, 0, startAngle, endAngle, true);
    g.setColour (juce::Colour (0xff4a4648));
    g.strokePath (back, juce::PathStrokeType (R * 0.12f));

    // los controles bipolares (pan) se encienden desde el centro
    const bool bipolar = slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0
                         && std::abs (slider.getMinimum() + slider.getMaximum()) < 1.0e-6;
    const float from = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;
    lit.addCentredArc (c.x, c.y, arcR, arcR, 0, juce::jmin (from, angle), juce::jmax (from, angle), true);
    g.setColour (juce::Colour (0x55ff2020));
    g.strokePath (lit, juce::PathStrokeType (R * 0.24f));
    g.setColour (juce::Colour (0xffff2a22));
    g.strokePath (lit, juce::PathStrokeType (R * 0.12f));
    g.setColour (juce::Colour (0xffffb0a0));
    g.strokePath (lit, juce::PathStrokeType (R * 0.03f));

    // cuerpo metalico
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffb8b8bc), c.x - R * 0.5f, c.y - R * 0.6f,
                                             juce::Colour (0xff111012), c.x + R * 0.4f, c.y + R * 0.6f, false));
    g.fillEllipse (circle (R * 0.68f));
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a383b), c.x - R * 0.3f, c.y - R * 0.4f,
                                             juce::Colour (0xff060506), c.x + R * 0.3f, c.y + R * 0.5f, true));
    g.fillEllipse (circle (R * 0.60f));

    juce::Path pointer;
    pointer.addRoundedRectangle (-R * 0.045f, -R * 0.57f, R * 0.09f, R * 0.27f, R * 0.04f);
    g.setColour (juce::Colour (0xffff2a22));
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (c.x, c.y));

    if (slider.isMouseOverOrDragging())
    {
        g.setColour (juce::Colour (0x66ff4030));
        g.drawEllipse (circle (R * 0.70f), 1.5f);
    }
}

int DragonLookAndFeel::getSliderThumbRadius (juce::Slider& s)
{
    return s.isVertical() ? 21 : 8;
}

void DragonLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float sliderPos,
                                          float, float, juce::Slider::SliderStyle, juce::Slider& slider)
{
    if (slider.isVertical())
    {
        const auto thumb = juce::Rectangle<float> (32.0f, 42.0f)
                               .withCentre ({ (float) x + (float) w * 0.5f, sliderPos });
        g.setColour (juce::Colour (0xaa000000));
        g.fillRoundedRectangle (thumb.translated (0, 4).expanded (2), 5.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd6d6da), thumb.getX(), thumb.getY(),
                                                 juce::Colour (0xff242326), thumb.getX(), thumb.getBottom(), false));
        g.fillRoundedRectangle (thumb, 4.0f);
        g.setColour (juce::Colour (0xff0a090a));
        g.drawRoundedRectangle (thumb, 4.0f, 1.5f);
        g.fillRect (thumb.withSizeKeepingCentre (30.0f, 9.0f));
        g.setColour (juce::Colours::white);
        g.fillRect (thumb.withSizeKeepingCentre (28.0f, 3.0f));
        return;
    }

    // mini deslizador horizontal
    const auto track = juce::Rectangle<float> ((float) x, (float) y + (float) h * 0.5f - 3.0f, (float) w, 6.0f);
    g.setColour (juce::Colour (0xff1c191b));
    g.fillRoundedRectangle (track, 3.0f);
    g.setColour (juce::Colour (0xffff2a22));
    g.fillRoundedRectangle (track.withRight (sliderPos), 3.0f);
    const auto knob = juce::Rectangle<float> (14.0f, 18.0f).withCentre ({ sliderPos, track.getCentreY() });
    g.setGradientFill (juce::ColourGradient (juce::Colours::white, knob.getX(), knob.getY(),
                                             juce::Colour (0xff555258), knob.getX(), knob.getBottom(), false));
    g.fillRoundedRectangle (knob, 3.0f);
}

void DragonLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                              bool over, bool down)
{
    // botones invisibles: solo anaden brillo sobre el arte de fondo
    const auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    if (b.getProperties()["framed"])
    {
        g.setColour (juce::Colour (down ? 0xff5a0a0c : 0xee141113));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (juce::Colour (over ? 0xffff4a40 : 0xffb0141a));
        g.drawRoundedRectangle (r, 4.0f, 1.5f);
    }
    else if (over || down)
    {
        g.setColour (juce::Colour (down ? 0x66ff2020 : 0x30ff3030));
        g.fillRoundedRectangle (r, 4.0f);
    }
}

void DragonLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setColour (juce::Colours::white);
    const float height = b.getProperties().getWithDefault ("fontHeight", 15.0f);
    g.setFont (boldFont (height));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (3, 0), juce::Justification::centred, 1, 0.7f);
}
