#include "Modulation.h"

float Lfo::next (int shape, float rate, int n, double sr, juce::Random& rng)
{
    phase += rate * n / sr;
    if (phase >= 1.0)
    {
        phase -= std::floor (phase);
        held = rng.nextFloat() * 2.0f - 1.0f;
    }
    const float p = (float) phase;
    switch (shape)
    {
        case 1:  return 1.0f - 4.0f * std::abs (p - 0.5f);
        case 2:  return 2.0f * p - 1.0f;
        case 3:  return p < 0.5f ? 1.0f : -1.0f;
        case 4:  return held;
        default: return std::sin (p * juce::MathConstants<float>::twoPi);
    }
}

Modulation::Modulation (juce::AudioProcessorValueTreeState& s)
{
    // Los punteros se resuelven aquí: cero búsquedas por String en el hilo de audio
    for (int m = 0; m < Params::numMacros; ++m)
        macros[(size_t) m] = s.getRawParameterValue ("macro" + juce::String (m + 1));

    for (int d = 0; d < Dest::count; ++d)
    {
        auto& slot = slots[(size_t) d];
        const juce::String id (destInfo (d).id);
        slot.range = &s.getParameter (id)->getNormalisableRange();
        slot.base = s.getRawParameterValue (id);
        for (int m = 0; m < Params::numMacros; ++m)
            slot.macro[(size_t) m] = s.getRawParameterValue (Params::modId (d, ("m" + juce::String (m + 1)).toRawUTF8()));
        slot.env = s.getRawParameterValue (Params::modId (d, "env"));
        slot.depth = s.getRawParameterValue (Params::modId (d, "lfoDepth"));
        slot.rate = s.getRawParameterValue (Params::modId (d, "lfoRate"));
        slot.shape = s.getRawParameterValue (Params::modId (d, "lfoShape"));
    }
    attack = s.getRawParameterValue ("envAttack");
    release = s.getRawParameterValue ("envRelease");
    envGain = s.getRawParameterValue ("envGain");
}

void Modulation::prepare (double sampleRate)
{
    sr = sampleRate;
    follower.prepare (sr);
    for (auto& s : slots)
    {
        s.smooth.reset (sr, 0.03);
        s.smooth.setCurrentAndTargetValue (s.range->convertTo0to1 (s.base->load()));
        s.lfo = {};
    }
    for (size_t m = 0; m < macros.size(); ++m)
    {
        macroSmooth[m].reset (sr, 0.03);
        macroSmooth[m].setCurrentAndTargetValue (macros[m]->load());
    }
}

void Modulation::update (const float* inL, const float* inR, int n)
{
    const float env = juce::jmin (1.0f, envGain->load()
                        * follower.process (inL, inR, n, attack->load(), release->load()));

    std::array<float, Params::numMacros> mv {};
    for (size_t m = 0; m < mv.size(); ++m)
    {
        macroSmooth[m].setTargetValue (macros[m]->load());
        mv[m] = macroSmooth[m].skip (n);
    }

    for (size_t d = 0; d < slots.size(); ++d)
    {
        auto& s = slots[d];
        s.smooth.setTargetValue (s.range->convertTo0to1 (s.base->load()));
        float v = s.smooth.skip (n);

        for (size_t m = 0; m < mv.size(); ++m)
            v += mv[m] * s.macro[m]->load();
        v += env * s.env->load();

        const float depth = s.depth->load();
        if (depth > 0.0f)
            v += 0.5f * depth * s.lfo.next ((int) s.shape->load(), s.rate->load(), n, sr, rng);

        values[d] = s.range->convertFrom0to1 (juce::jlimit (0.0f, 1.0f, v));
    }
}
