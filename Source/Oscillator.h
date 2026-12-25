#pragma once

namespace dsff
{
// Oscilador con correccion PolyBLEP (reduce el aliasing de sierra y pulso).
class Oscillator
{
public:
    void reset (float startPhase) noexcept;
    void setFrequency (float hz, float sampleRate) noexcept;
    float saw() noexcept;
    float pulse (float width) noexcept;
    float sine() noexcept;

private:
    float polyBlep (float t) const noexcept;
    void advance() noexcept;

    float phase = 0.0f;
    float inc = 0.0f;
};

// Seno rapido; fase normalizada en ciclos (0..1).
float fastSine (float phase01) noexcept;
}
