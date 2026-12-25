#include "Effects.h"
#include <cmath>

namespace dsff
{
namespace
{
    constexpr float twoPi = 6.28318530718f;

    float readLine (const float* data, int size, int write, float delaySamples) noexcept
    {
        float pos = (float) write - delaySamples;
        while (pos < 0.0f) pos += (float) size;
        const int i0 = (int) pos % size;
        const int i1 = (i0 + 1) % size;
        const float frac = pos - std::floor (pos);
        return data[i0] + (data[i1] - data[i0]) * frac;
    }
}

//==============================================================================
void Distortion::prepare (double sampleRate)
{
    sr = (float) sampleRate;
    mixSmooth.reset (sampleRate, 0.03);
    driveSmooth.reset (sampleRate, 0.03);
    reset();
}

void Distortion::reset() noexcept
{
    for (int c = 0; c < 2; ++c) tone[c] = dcX[c] = dcY[c] = 0.0f;
}

void Distortion::process (float* l, float* r, int n, float toneHz, float depth, float mix) noexcept
{
    mixSmooth.setTargetValue (mix);
    driveSmooth.setTargetValue (1.0f + depth * depth * 40.0f);
    const float a = 1.0f - std::exp (-twoPi * juce::jmin (toneHz, 0.45f * sr) / sr);
    float* ch[2] = { l, r };

    for (int i = 0; i < n; ++i)
    {
        const float m = mixSmooth.getNextValue();
        const float drive = driveSmooth.getNextValue();
        const float makeup = 0.6f / std::tanh (juce::jmin (drive, 6.0f) * 0.35f + 0.2f);
        for (int c = 0; c < 2; ++c)
        {
            const float x = ch[c][i];
            const float shaped = std::tanh (x * drive + 0.15f) - std::tanh (0.15f); // armonicos pares
            tone[c] += a * (shaped - tone[c]);
            const float hp = tone[c] - dcX[c] + 0.995f * dcY[c];
            dcX[c] = tone[c];
            dcY[c] = hp;
            ch[c][i] = x + (hp * makeup * 0.5f - x) * m;
        }
    }
}

//==============================================================================
void Chorus::prepare (double sampleRate)
{
    sr = (float) sampleRate;
    line.setSize (2, (int) (sampleRate * 0.05) + 4);
    mixSmooth.reset (sampleRate, 0.03);
    depthSmooth.reset (sampleRate, 0.1);
    reset();
}

void Chorus::reset() noexcept
{
    line.clear();
    write = 0;
    phase = 0.0f;
}

void Chorus::process (float* l, float* r, int n, float rateHz, float depth, float mix) noexcept
{
    mixSmooth.setTargetValue (mix);
    depthSmooth.setTargetValue (depth);
    const int size = line.getNumSamples();
    auto* bl = line.getWritePointer (0);
    auto* br = line.getWritePointer (1);

    for (int i = 0; i < n; ++i)
    {
        const float m = mixSmooth.getNextValue();
        const float d = depthSmooth.getNextValue();
        bl[write] = l[i];
        br[write] = r[i];
        const float dl = (0.012f + 0.008f * d * std::sin (twoPi * phase)) * sr;
        const float dr = (0.012f + 0.008f * d * std::sin (twoPi * (phase + 0.25f))) * sr;
        const float wl = readLine (bl, size, write, dl);
        const float wr = readLine (br, size, write, dr);
        l[i] += (wl - l[i]) * m * 0.5f;
        r[i] += (wr - r[i]) * m * 0.5f;
        write = (write + 1) % size;
        phase += rateHz / sr;
        if (phase >= 1.0f) phase -= 1.0f;
    }
}

//==============================================================================
void StereoDelay::prepare (double sampleRate)
{
    sr = (float) sampleRate;
    line.setSize (2, (int) (sampleRate * 4.0) + 4);
    for (auto& t : timeSmooth) t.reset (sampleRate, 0.15);
    mixSmooth.reset (sampleRate, 0.03);
    fbSmooth.reset (sampleRate, 0.03);
    reset();
}

void StereoDelay::reset() noexcept
{
    line.clear();
    write = 0;
    damp[0] = damp[1] = 0.0f;
}

void StereoDelay::process (float* l, float* r, int n, float secondsL, float secondsR, float feedback, float mix) noexcept
{
    const int size = line.getNumSamples();
    const float maxSamples = (float) (size - 3);
    timeSmooth[0].setTargetValue (juce::jlimit (1.0f, maxSamples, secondsL * sr));
    timeSmooth[1].setTargetValue (juce::jlimit (1.0f, maxSamples, secondsR * sr));
    mixSmooth.setTargetValue (mix);
    fbSmooth.setTargetValue (juce::jlimit (0.0f, 0.95f, feedback));
    float* ch[2] = { l, r };

    for (int i = 0; i < n; ++i)
    {
        const float m = mixSmooth.getNextValue();
        const float fb = fbSmooth.getNextValue();
        for (int c = 0; c < 2; ++c)
        {
            auto* buf = line.getWritePointer (c);
            const float wet = readLine (buf, size, write, timeSmooth[c].getNextValue());
            damp[c] += 0.55f * (wet - damp[c]);       // repeticiones algo mas oscuras
            buf[write] = ch[c][i] + damp[c] * fb;
            ch[c][i] += wet * m;
        }
        write = (write + 1) % size;
    }
}

//==============================================================================
void Reverb::prepare (double sampleRate, int maxBlock)
{
    sr = (float) sampleRate;
    reverb.setSampleRate (sampleRate);
    wet.setSize (2, maxBlock);
    mixSmooth.reset (sampleRate, 0.03);
    reset();
}

void Reverb::reset() noexcept
{
    reverb.reset();
    wet.clear();
    soft[0] = soft[1] = 0.0f;
}

void Reverb::process (float* l, float* r, int n, float size, float damping, float softness, float mix) noexcept
{
    juce::Reverb::Parameters rp;
    rp.roomSize = size;
    rp.damping = damping;
    rp.wetLevel = 0.34f;
    rp.dryLevel = 0.0f;
    rp.width = 1.0f;
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);

    auto* wl = wet.getWritePointer (0);
    auto* wr = wet.getWritePointer (1);
    juce::FloatVectorOperations::copy (wl, l, n);
    juce::FloatVectorOperations::copy (wr, r, n);
    reverb.processStereo (wl, wr, n);

    // SUAVIDAD: redondea los agudos de la cola (18 kHz -> 1.2 kHz)
    const float hz = 18000.0f * std::pow (1200.0f / 18000.0f, softness);
    const float a = 1.0f - std::exp (-twoPi * juce::jmin (hz, 0.45f * sr) / sr);
    mixSmooth.setTargetValue (mix);
    for (int i = 0; i < n; ++i)
    {
        const float m = mixSmooth.getNextValue();
        soft[0] += a * (wl[i] - soft[0]);
        soft[1] += a * (wr[i] - soft[1]);
        l[i] = l[i] * (1.0f - 0.45f * m) + soft[0] * m;
        r[i] = r[i] * (1.0f - 0.45f * m) + soft[1] * m;
    }
}

//==============================================================================
void Effects::prepare (double sampleRate, int maxBlock)
{
    distortion.prepare (sampleRate);
    chorus.prepare (sampleRate);
    delay.prepare (sampleRate);
    reverb.prepare (sampleRate, maxBlock);
    for (auto* s : { &width, &panL, &panR, &volume }) s->reset (sampleRate, 0.03);
    reset();
}

void Effects::reset() noexcept
{
    distortion.reset();
    chorus.reset();
    delay.reset();
    reverb.reset();
}

void Effects::process (float* l, float* r, int n, const ParamSnapshot& p, double bpm) noexcept
{
    distortion.process (l, r, n, p[pDistFreq], p[pDistDepth], p[pDistMix]);
    chorus.process (l, r, n, p[pChorusRate], p[pChorusDepth], p[pChorusMix]);

    auto delaySeconds = [&] (int syncParam, float freeScale)
    {
        const int idx = juce::jlimit (0, 13, juce::roundToInt (p[syncParam]));
        if (idx == 0) return p[pDelayTime] * freeScale;
        float s = syncBeats[idx] * (float) (60.0 / juce::jlimit (20.0, 999.0, bpm));
        while (s > 4.0f) s *= 0.5f;
        return s;
    };
    delay.process (l, r, n, delaySeconds (pSyncLeft, 1.0f), delaySeconds (pSyncRight, 1.0f),
                   p[pDelayFeedback], p[pDelayMix]);

    reverb.process (l, r, n, p[pRevSize], p[pRevDamping], p[pRevSoftness], p[pRevMix]);

    const float pan = p[pPan];
    width.setTargetValue (p[pWidth]);
    panL.setTargetValue (juce::jmin (1.0f, 1.0f - pan));
    panR.setTargetValue (juce::jmin (1.0f, 1.0f + pan));
    volume.setTargetValue (juce::Decibels::decibelsToGain (p[pVolume], -60.0f));

    // limitador suave: transparente por debajo de -3 dB
    auto softClip = [] (float x) noexcept
    {
        const float a = std::abs (x);
        if (a <= 0.7f) return x;
        return std::copysign (0.7f + 0.29f * std::tanh ((a - 0.7f) / 0.29f), x);
    };

    for (int i = 0; i < n; ++i)
    {
        const float w = width.getNextValue();
        const float v = volume.getNextValue();
        const float mid = 0.5f * (l[i] + r[i]);
        const float side = 0.5f * (l[i] - r[i]) * w;
        l[i] = softClip ((mid + side) * v * panL.getNextValue());
        r[i] = softClip ((mid - side) * v * panR.getNextValue());
    }
}
}
