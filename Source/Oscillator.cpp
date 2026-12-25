#include "Oscillator.h"
#include <algorithm>
#include <cmath>

namespace dsff
{
float fastSine (float p) noexcept
{
    p -= std::floor (p);
    const float x = p * 2.0f - 1.0f;                 // -1..1
    float y = 4.0f * x * (1.0f - std::abs (x));      // aproximacion parabolica
    y += 0.225f * (y * std::abs (y) - y);
    return -y;
}

void Oscillator::reset (float startPhase) noexcept
{
    phase = startPhase - std::floor (startPhase);
}

void Oscillator::setFrequency (float hz, float sampleRate) noexcept
{
    inc = std::clamp (hz / sampleRate, 0.0f, 0.45f);
}

float Oscillator::polyBlep (float t) const noexcept
{
    if (inc <= 0.0f) return 0.0f;
    if (t < inc)        { t /= inc;          return t + t - t * t - 1.0f; }
    if (t > 1.0f - inc) { t = (t - 1.0f) / inc; return t * t + t + t + 1.0f; }
    return 0.0f;
}

void Oscillator::advance() noexcept
{
    phase += inc;
    if (phase >= 1.0f) phase -= 1.0f;
}

float Oscillator::saw() noexcept
{
    const float out = 2.0f * phase - 1.0f - polyBlep (phase);
    advance();
    return out;
}

float Oscillator::pulse (float width) noexcept
{
    float out = phase < width ? 1.0f : -1.0f;
    out += polyBlep (phase);
    float t = phase - width;
    if (t < 0.0f) t += 1.0f;
    out -= polyBlep (t);
    out -= 2.0f * width - 1.0f;                      // sin componente continua
    advance();
    return out;
}

float Oscillator::sine() noexcept
{
    const float out = fastSine (phase);
    advance();
    return out;
}
}
