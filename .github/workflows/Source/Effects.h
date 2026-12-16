#pragma once
#include <juce_dsp/juce_dsp.h>

struct FxParams
{
    int filterType = 0, fx3Type = 0;
    bool filterOn = true, delayOn = true, fx3On = true;
    float cutoff = 20000, reso = 0.707f, filterMix = 1;
    float delayMs = 350, feedback = 0.4f, delayMix = 0;
    float amount = 0.6f, tone = 0.5f, fx3Mix = 0;
};

// Tres ranuras en serie: filtro -> delay -> reverb/drive.
class EffectsChain
{
public:
    void prepare (double sampleRate, int maxBlock)
    {
        sr = sampleRate;
        filter.prepare ({ sr, (juce::uint32) maxBlock, 2 });
        reverb.setSampleRate (sr);
        line.setSize (2, (int) (sr * 2.1));
        for (auto* s : { &fMix, &dMix, &rMix }) { s->reset (sr, 0.02); s->setCurrentAndTargetValue (0); }
        time.reset (sr, 0.2);
        time.setCurrentAndTargetValue ((float) (0.35 * sr));
        reset();
    }

    void reset()
    {
        filter.reset(); reverb.reset(); line.clear();
        write = 0; toneState[0] = toneState[1] = 0;
    }

    void process (float* l, float* r, int n, const FxParams& p) // n <= maxBlock
    {
        using Type = juce::dsp::StateVariableTPTFilterType;
        filter.setType (p.filterType == 1 ? Type::highpass : p.filterType == 2 ? Type::bandpass : Type::lowpass);
        filter.setCutoffFrequency (juce::jmin (p.cutoff, (float) (sr * 0.45)));
        filter.setResonance (p.reso);
        fMix.setTargetValue (p.filterOn ? p.filterMix : 0.0f);
        dMix.setTargetValue (p.delayOn ? p.delayMix : 0.0f);
        rMix.setTargetValue (p.fx3On ? p.fx3Mix : 0.0f);
        time.setTargetValue ((float) (p.delayMs * 0.001 * sr));

        const int len = line.getNumSamples();
        float* io[2] = { l, r };

        for (int i = 0; i < n; ++i)
        {
            const float f = fMix.getNextValue(), d = dMix.getNextValue(), t = time.getNextValue();
            float rp = (float) write - t;
            if (rp < 0) rp += (float) len;
            const int a = (int) rp % len, b = (a + 1) % len;
            const float frac = rp - std::floor (rp);

            for (int c = 0; c < 2; ++c)
            {
                float x = io[c][i];
                x += f * (filter.processSample (c, x) - x);

                float* buf = line.getWritePointer (c);
                const float echo = buf[a] + frac * (buf[b] - buf[a]);
                buf[write] = x + echo * p.feedback;
                io[c][i] = x + d * echo;
            }
            write = (write + 1) % len;
        }
        filter.snapToZero();

        juce::Reverb::Parameters rp;
        rp.roomSize = p.amount; rp.damping = p.tone; rp.wetLevel = 0.33f; rp.dryLevel = 0.0f; rp.width = 1.0f;
        reverb.setParameters (rp);

        // Se calculan ambos tipos de FX3 solo cuando hace falta
        float wl[64], wr[64];
        jassert (n <= 64);
        juce::FloatVectorOperations::copy (wl, l, n);
        juce::FloatVectorOperations::copy (wr, r, n);

        if (p.fx3Type == 0)
            reverb.processStereo (wl, wr, n);
        else
        {
            const float k = 1.0f + p.amount * 20.0f;
            const float coef = 0.05f + 0.95f * p.tone * p.tone;
            float* w[2] = { wl, wr };
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < n; ++i)
                {
                    toneState[c] += coef * (std::tanh (k * w[c][i]) / std::tanh (k) - toneState[c]);
                    w[c][i] = toneState[c];
                }
        }

        for (int i = 0; i < n; ++i)
        {
            const float m = rMix.getNextValue();
            l[i] += m * (wl[i] - l[i]);
            r[i] += m * (wr[i] - r[i]);
        }
    }

private:
    double sr = 44100.0;
    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::Reverb reverb;
    juce::AudioBuffer<float> line;
    int write = 0;
    float toneState[2] {};
    juce::SmoothedValue<float> fMix, dMix, rMix, time;
};
