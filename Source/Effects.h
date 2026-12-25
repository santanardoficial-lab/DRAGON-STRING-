#pragma once
#include "Parameters.h"
#include <juce_dsp/juce_dsp.h>

namespace dsff
{
class Distortion
{
public:
    void prepare (double sampleRate);
    void reset() noexcept;
    void process (float* l, float* r, int n, float toneHz, float depth, float mix) noexcept;
private:
    float sr = 44100.0f;
    float tone[2] {}, dcX[2] {}, dcY[2] {};
    juce::SmoothedValue<float> mixSmooth, driveSmooth;
};

class Chorus
{
public:
    void prepare (double sampleRate);
    void reset() noexcept;
    void process (float* l, float* r, int n, float rateHz, float depth, float mix) noexcept;
private:
    float sr = 44100.0f, phase = 0.0f;
    juce::AudioBuffer<float> line;
    int write = 0;
    juce::SmoothedValue<float> mixSmooth, depthSmooth;
};

class StereoDelay
{
public:
    void prepare (double sampleRate);
    void reset() noexcept;
    void process (float* l, float* r, int n, float secondsL, float secondsR, float feedback, float mix) noexcept;
private:
    float sr = 44100.0f;
    juce::AudioBuffer<float> line;
    int write = 0;
    float damp[2] {};
    juce::SmoothedValue<float> timeSmooth[2], mixSmooth, fbSmooth;
};

class Reverb
{
public:
    void prepare (double sampleRate, int maxBlock);
    void reset() noexcept;
    void process (float* l, float* r, int n, float size, float damping, float softness, float mix) noexcept;
private:
    float sr = 44100.0f;
    juce::Reverb reverb;
    juce::AudioBuffer<float> wet;
    float soft[2] {};
    juce::SmoothedValue<float> mixSmooth;
};

// Cadena completa: distorsion, chorus, delay, reverb, amplitud, pan y volumen.
class Effects
{
public:
    void prepare (double sampleRate, int maxBlock);
    void reset() noexcept;
    // n nunca supera el maxBlock de prepare()
    void process (float* l, float* r, int n, const ParamSnapshot& p, double bpm) noexcept;
private:
    Distortion distortion;
    Chorus chorus;
    StereoDelay delay;
    Reverb reverb;
    juce::SmoothedValue<float> width, panL, panR, volume;
};
}
