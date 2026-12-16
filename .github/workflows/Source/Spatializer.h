#pragma once
#include <juce_audio_basics/juce_audio_basics.h>

// Decide el paneo de cada grano según la trayectoria elegida.
class Spatializer
{
public:
    enum Mode { Static = 0, Sweep, Circular, Random, PingPong };
    struct Pos { float pan, gain; };

    void reset() { phase = 0.0; flip = false; }

    void advance (int samples, double sampleRate, float rateHz)
    {
        phase += rateHz * samples / sampleRate;
        phase -= std::floor (phase);
    }

    Pos next (int mode, float depth, float basePan, float spray, juce::Random& rng)
    {
        float t = 0.0f, gain = 1.0f;
        const float angle = (float) phase * juce::MathConstants<float>::twoPi;

        switch (mode)
        {
            case Sweep:    t = (float) phase * 2.0f - 1.0f; break;
            case Circular: t = std::sin (angle);
                           gain = 1.0f - 0.35f * depth * (1.0f - std::cos (angle)); // "detrás" suena más bajo
                           break;
            case Random:   t = rng.nextFloat() * 2.0f - 1.0f; break;
            case PingPong: flip = ! flip; t = flip ? -1.0f : 1.0f; break;
            default:       break;
        }

        const float pan = basePan + t * depth + spray * (rng.nextFloat() * 2.0f - 1.0f);
        return { juce::jlimit (-1.0f, 1.0f, pan), gain };
    }

private:
    double phase = 0.0;
    bool flip = false;
};
