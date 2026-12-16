#pragma once
#include <array>
#include "Parameters.h"

class EnvelopeFollower
{
public:
    void prepare (double sampleRate) { sr = sampleRate; env = 0.0f; }
    float process (const float* l, const float* r, int n, float attackMs, float releaseMs)
    {
        const float a = (float) std::exp (-1.0 / (attackMs * 0.001 * sr));
        const float rel = (float) std::exp (-1.0 / (releaseMs * 0.001 * sr));
        for (int i = 0; i < n; ++i)
        {
            const float x = juce::jmax (std::abs (l[i]), std::abs (r[i]));
            env = x + (x > env ? a : rel) * (env - x);
        }
        return env;
    }
private:
    double sr = 44100.0;
    float env = 0.0f;
};

struct Lfo
{
    double phase = 0.0;
    float held = 0.0f;
    float next (int shape, float rate, int n, double sr, juce::Random& rng); // -1..1
};

// Calcula el valor final de cada destino: base suavizada + macros + env + LFO.
class Modulation
{
public:
    explicit Modulation (juce::AudioProcessorValueTreeState&);
    void prepare (double sampleRate);
    void update (const float* inL, const float* inR, int numSamples);
    float get (Dest::ID d) const { return values[(size_t) d]; }

private:
    struct Slot
    {
        const juce::NormalisableRange<float>* range = nullptr;
        std::atomic<float>* base = nullptr;
        std::array<std::atomic<float>*, Params::numMacros> macro {};
        std::atomic<float> *env = nullptr, *depth = nullptr, *rate = nullptr, *shape = nullptr;
        juce::SmoothedValue<float> smooth;
        Lfo lfo;
    };

    std::array<Slot, Dest::count> slots;
    std::array<float, Dest::count> values {};
    std::array<std::atomic<float>*, Params::numMacros> macros {};
    std::array<juce::SmoothedValue<float>, Params::numMacros> macroSmooth;
    std::atomic<float> *attack, *release, *envGain;
    EnvelopeFollower follower;
    juce::Random rng;
    double sr = 44100.0;
};
