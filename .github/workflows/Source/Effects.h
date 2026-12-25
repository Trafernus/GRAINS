#pragma once
#include <vector>
#include <juce_dsp/juce_dsp.h>

struct FxParams
{
    int filterType = 0, fx3Type = 0;       // fx3Type: 0 Hall, 1 Drive, 2 Plate, 3 Room
    bool filterOn = true, delayOn = true, fx3On = true, delayPing = false;
    float cutoff = 20000, reso = 0.707f, filterMix = 1;
    float delayMs = 350, feedback = 0.4f, delayMix = 0;
    float amount = 0.6f, tone = 0.5f, fx3Mix = 0;
};

namespace fx
{
    inline float lncosh (float x) { x = std::abs (x); return x + std::log1p (std::exp (-2.0f * x)) - 0.6931472f; }

    // tanh con antialiasing de primer orden (ADAA): satura sin generar aliasing audible
    struct AdaaTanh
    {
        float x1 = 0, f1 = 0;
        float process (float x)
        {
            const float f = lncosh (x), d = x - x1;
            const float y = std::abs (d) < 1.0e-4f ? std::tanh (0.5f * (x + x1)) : (f - f1) / d;
            x1 = x; f1 = f;
            return y;
        }
        void reset() { x1 = f1 = 0; }
    };

    inline float onePole (double sr, float hz) { return 1.0f - std::exp (-juce::MathConstants<float>::twoPi * hz / (float) sr); }

    struct Allpass
    {
        std::vector<float> buf; int pos = 0; float g = 0.6f;
        void prepare (int len) { buf.assign ((size_t) juce::jmax (2, len), 0.0f); pos = 0; }
        float process (float x)
        {
            const float d = buf[(size_t) pos];
            const float v = x - g * d;
            buf[(size_t) pos] = v;
            if (++pos >= (int) buf.size()) pos = 0;
            return d + g * v;
        }
    };
}

// Reverb FDN de 8 líneas (matriz Hadamard), con difusión de entrada, pre-delay,
// amortiguación por línea y modulación lenta que evita el timbre metálico.
class Fdn8Reverb
{
public:
    static constexpr int N = 8;

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        maxLen = (int) (sr * 0.22) + 8;
        for (auto& l : line) l.assign ((size_t) maxLen, 0.0f);
        for (auto& p : pre) p.assign ((size_t) (sr * 0.06) + 8, 0.0f);
        static constexpr int apLen[4] = { 142, 107, 379, 277 };
        for (int c = 0; c < 2; ++c)
            for (int k = 0; k < 4; ++k)
                ap[c][k].prepare ((int) (apLen[k] * sr / 44100.0) + c * 7);
        for (int i = 0; i < N; ++i) phase[i] = 0.37f * (float) i;
        inLpA = fx::onePole (sr, 130.0f);
        reset();
    }

    void reset()
    {
        for (auto& l : line) std::fill (l.begin(), l.end(), 0.0f);
        for (auto& p : pre) std::fill (p.begin(), p.end(), 0.0f);
        for (int i = 0; i < N; ++i) damp[i] = 0.0f;
        w = pw = 0; inLp[0] = inLp[1] = 0;
        for (auto& c : ap) for (auto& a : c) std::fill (a.buf.begin(), a.buf.end(), 0.0f);
    }

    // type: 0 Hall, 2 Plate, 3 Room. amount 0..1 = decaimiento; tone 0..1 = más oscuro
    void setParams (int type, float amount, float tone)
    {
        static constexpr float base[N] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.0f, 59.3f, 67.9f, 79.3f };
        const float scale = type == 2 ? 0.62f : type == 3 ? 0.34f : 1.0f;
        const float rtMin = type == 3 ? 0.2f : 0.5f, rtMax = type == 3 ? 1.6f : type == 2 ? 6.0f : 14.0f;
        const float rt60 = rtMin + (rtMax - rtMin) * amount * amount;
        const float mix = type == 2 ? 0.0f : 1.0f;
        predelay = (int) (sr * (type == 0 ? 0.018 : type == 2 ? 0.004 : 0.0) * mix + (type == 0 ? 0 : 0));
        for (int i = 0; i < N; ++i)
        {
            len[i] = base[i] * 0.001f * scale * (float) sr;
            gTarget[i] = std::pow (10.0f, -3.0f * len[i] / (rt60 * (float) sr));
        }
        const float fc = juce::jlimit (900.0f, 18000.0f, 18000.0f * std::pow (0.07f, tone));
        dampA = fx::onePole (sr, juce::jmin (fc, (float) sr * 0.45f));
        modDepth = (type == 3 ? 1.5f : 6.0f) * (float) sr / 44100.0f;
        for (int i = 0; i < N; ++i) g[i] += 0.2f * (gTarget[i] - g[i]); // llega suave al valor objetivo
    }

    void process (float inL, float inR, float& outL, float& outR)
    {
        // entrada: filtro pasa-altos suave + pre-delay + difusión
        inLp[0] += inLpA * (inL - inLp[0]);
        inLp[1] += inLpA * (inR - inLp[1]);
        float x[2] = { inL - inLp[0], inR - inLp[1] };
        const int psz = (int) pre[0].size();
        for (int c = 0; c < 2; ++c)
        {
            pre[c][(size_t) pw] = x[c];
            int rp = pw - predelay; if (rp < 0) rp += psz;
            x[c] = pre[c][(size_t) rp];
            for (auto& a : ap[c]) x[c] = a.process (x[c]);
        }
        if (++pw >= psz) pw = 0;

        float v[N], d[N];
        for (int i = 0; i < N; ++i)
        {
            phase[i] += 0.00004f * (1.0f + 0.13f * (float) i);
            if (phase[i] > 1.0f) phase[i] -= 1.0f;
            float rd = (float) w - (len[i] + modDepth * std::sin (juce::MathConstants<float>::twoPi * phase[i]));
            while (rd < 0) rd += (float) maxLen;
            const int a = (int) rd; const float f = rd - (float) a;
            const int b = a + 1 >= maxLen ? 0 : a + 1;
            d[i] = line[i][(size_t) a] + f * (line[i][(size_t) b] - line[i][(size_t) a]);
            damp[i] += dampA * (d[i] - damp[i]);
            v[i] = damp[i] * g[i];
        }

        // Hadamard 8x8 (ortogonal, conserva energía)
        for (int s = 1; s < N; s <<= 1)
            for (int i = 0; i < N; i += s << 1)
                for (int j = i; j < i + s; ++j) { const float p = v[j], q = v[j + s]; v[j] = p + q; v[j + s] = p - q; }
        constexpr float k = 0.35355339f;

        for (int i = 0; i < N; ++i)
            line[i][(size_t) w] = v[i] * k + 0.5f * x[i & 1];
        if (++w >= maxLen) w = 0;

        outL = (damp[0] - damp[2] + damp[4] - damp[6]) * 0.42f;
        outR = (damp[1] - damp[3] + damp[5] - damp[7]) * 0.42f;
    }

private:
    double sr = 44100.0;
    int maxLen = 1, w = 0, pw = 0, predelay = 0;
    std::vector<float> line[N], pre[2];
    fx::Allpass ap[2][4];
    float len[N] {}, g[N] { 0.8f, 0.8f, 0.8f, 0.8f, 0.8f, 0.8f, 0.8f, 0.8f }, gTarget[N] {}, damp[N] {}, phase[N] {};
    float dampA = 0.3f, modDepth = 6.0f, inLpA = 0.02f, inLp[2] {};
};

// Delay estéreo: interpolación cúbica, ligero vaivén de cinta, realimentación
// filtrada y saturada, y modo ping-pong.
class StereoDelay
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        size = (int) (sr * 2.2) + 8;
        for (auto& b : buf) b.assign ((size_t) size, 0.0f);
        lpA = fx::onePole (sr, 5500.0f);
        hpA = fx::onePole (sr, 90.0f);
        reset();
    }
    void reset()
    {
        for (auto& b : buf) std::fill (b.begin(), b.end(), 0.0f);
        write = 0; wob = 0.0f;
        for (int c = 0; c < 2; ++c) lp1[c] = lp2[c] = hp[c] = 0.0f;
    }

    void process (float inL, float inR, float delaySamples, float feedback, bool ping, float& echoL, float& echoR)
    {
        wob += 0.35f / (float) sr; if (wob > 1.0f) wob -= 1.0f;
        const float t = juce::jlimit (4.0f, (float) size - 8.0f,
                                      delaySamples + 0.0003f * (float) sr * std::sin (juce::MathConstants<float>::twoPi * wob));
        float e[2];
        for (int c = 0; c < 2; ++c)
        {
            float rp = (float) write - t; while (rp < 0) rp += (float) size;
            const int i1 = (int) rp; const float f = rp - (float) i1;
            const auto& b = buf[c];
            const float xm = b[(size_t) ((i1 + size - 1) % size)], x0 = b[(size_t) i1];
            const float x1 = b[(size_t) ((i1 + 1) % size)], x2 = b[(size_t) ((i1 + 2) % size)];
            const float c1 = 0.5f * (x1 - xm), c2 = xm - 2.5f * x0 + 2.0f * x1 - 0.5f * x2, c3 = 0.5f * (x2 - xm) + 1.5f * (x0 - x1);
            e[c] = ((c3 * f + c2) * f + c1) * f + x0;
        }
        echoL = e[0]; echoR = e[1];

        float fb[2] = { ping ? e[1] : e[0], ping ? e[0] : e[1] };
        float in[2] = { inL, inR };
        if (ping) { in[0] = 0.5f * (inL + inR); in[1] = 0.0f; }

        for (int c = 0; c < 2; ++c)
        {
            lp1[c] += lpA * (fb[c] - lp1[c]);
            lp2[c] += lpA * (lp1[c] - lp2[c]);
            hp[c] += hpA * (lp2[c] - hp[c]);
            const float filtered = lp2[c] - hp[c];
            buf[c][(size_t) write] = in[c] + std::tanh (filtered * feedback * 1.1f);
        }
        if (++write >= size) write = 0;
    }

private:
    double sr = 44100.0;
    int size = 1, write = 0;
    std::vector<float> buf[2];
    float wob = 0, lpA = 0.2f, hpA = 0.01f, lp1[2] {}, lp2[2] {}, hp[2] {};
};

// Tres ranuras en serie: filtro -> delay -> reverb/drive.
class EffectsChain
{
public:
    void prepare (double sampleRate, int maxBlock)
    {
        sr = sampleRate;
        filter.prepare ({ sr, (juce::uint32) maxBlock, 2 });
        reverb.prepare (sr);
        delay.prepare (sr);
        for (auto* s : { &fMix, &dMix, &rMix }) { s->reset (sr, 0.03); s->setCurrentAndTargetValue (0); }
        time.reset (sr, 0.15);
        time.setCurrentAndTargetValue ((float) (0.35 * sr));
        toneA = 0.5f;
        reset();
    }

    void reset()
    {
        filter.reset(); reverb.reset(); delay.reset();
        toneState[0] = toneState[1] = 0;
        drive[0].reset(); drive[1].reset();
    }

    void process (float* l, float* r, int n, const FxParams& p) // n <= 64
    {
        using Type = juce::dsp::StateVariableTPTFilterType;
        filter.setType (p.filterType == 1 ? Type::highpass : p.filterType == 2 ? Type::bandpass : Type::lowpass);
        filter.setCutoffFrequency (juce::jlimit (20.0f, (float) (sr * 0.45), p.cutoff));
        filter.setResonance (p.reso);
        fMix.setTargetValue (p.filterOn ? p.filterMix : 0.0f);
        dMix.setTargetValue (p.delayOn ? p.delayMix : 0.0f);
        rMix.setTargetValue (p.fx3On ? p.fx3Mix : 0.0f);
        time.setTargetValue ((float) (p.delayMs * 0.001 * sr));

        float* io[2] = { l, r };
        for (int i = 0; i < n; ++i)
        {
            const float f = fMix.getNextValue(), d = dMix.getNextValue(), t = time.getNextValue();
            float x[2];
            for (int c = 0; c < 2; ++c)
            {
                x[c] = io[c][i];
                x[c] += f * (filter.processSample (c, x[c]) - x[c]);
            }
            float eL, eR;
            delay.process (x[0], x[1], t, p.feedback, p.delayPing, eL, eR);
            io[0][i] = x[0] + d * eL;
            io[1][i] = x[1] + d * eR;
        }
        filter.snapToZero();

        // Ranura 3 (solo se calcula si hay mezcla)
        const bool isDrive = p.fx3Type == 1;
        float wl[64], wr[64];
        jassert (n <= 64);
        if (! isDrive) reverb.setParams (p.fx3Type, p.amount, p.tone);
        const float k = 1.0f + p.amount * 20.0f, kn = 1.0f / (1.0f + 0.2f * (k - 1.0f)); // compensa el volumen que gana la saturación
        const float coef = 0.05f + 0.95f * p.tone * p.tone;

        for (int i = 0; i < n; ++i)
        {
            const float m = rMix.getNextValue();
            if (m < 1.0e-4f && rMix.getTargetValue() < 1.0e-4f)
            {   // ranura apagada: no gasta CPU (la cola de la reverb se vacía por sí sola)
                wl[i] = l[i]; wr[i] = r[i];
                if (! isDrive) { float a, b; reverb.process (0.0f, 0.0f, a, b); }
                continue;
            }
            if (isDrive)
            {
                float y[2] = { drive[0].process (l[i] * k) * kn, drive[1].process (r[i] * k) * kn };
                toneState[0] += coef * (y[0] - toneState[0]);
                toneState[1] += coef * (y[1] - toneState[1]);
                wl[i] = toneState[0]; wr[i] = toneState[1];
            }
            else
                reverb.process (l[i], r[i], wl[i], wr[i]);

            const float gd = std::cos (m * juce::MathConstants<float>::halfPi);
            const float gw = std::sin (m * juce::MathConstants<float>::halfPi);
            l[i] = l[i] * gd + wl[i] * gw;
            r[i] = r[i] * gd + wr[i] * gw;
        }
    }

private:
    double sr = 44100.0;
    juce::dsp::StateVariableTPTFilter<float> filter;
    Fdn8Reverb reverb;
    StereoDelay delay;
    fx::AdaaTanh drive[2];
    float toneState[2] {}, toneA = 0.5f;
    juce::SmoothedValue<float> fMix, dMix, rMix, time;
};
