#pragma once
#include <juce_audio_basics/juce_audio_basics.h>

// Vista del buffer circular que leen los granos.
struct RingView
{
    const float* ch[2];
    int size;

    // Interpolación Hermite de 4 puntos
    float read (int c, double pos) const
    {
        while (pos < 0)     pos += size;
        while (pos >= size) pos -= size;
        const int i = (int) pos;
        const float f = (float) (pos - i);
        const float* d = ch[c];
        const float xm = d[i > 0 ? i - 1 : size - 1];
        const float x0 = d[i];
        const float x1 = d[(i + 1) % size];
        const float x2 = d[(i + 2) % size];
        const float c1 = 0.5f * (x1 - xm);
        const float c2 = xm - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const float c3 = 0.5f * (x2 - xm) + 1.5f * (x0 - x1);
        return ((c3 * f + c2) * f + c1) * f + x0;
    }
};

// Flanco de coseno precalculado (ventana Hann/Tukey sin cos() por muestra).
struct WindowTable
{
    static constexpr int n = 1024;
    float t[n + 1];
    WindowTable()
    {
        for (int i = 0; i <= n; ++i)
            t[i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::pi * (float) i / n);
    }
};

struct GrainVoice
{
    bool active = false;
    double start = 0.0;        // índice absoluto, o inicio de la región en freeze
    double offset = 0.0;       // avance de lectura
    double loopLen = 0.0;      // > 0 : lee en bucle dentro de la región
    double loopFade = 0.0;
    double rate = 1.0;
    int age = 0, length = 1;
    float gainL = 0.0f, gainR = 0.0f;
    float invHalfAlpha = 2.0f; // 1 / (alpha/2); alpha=1 -> Hann
    float fade = 1.0f, fadeStep = 0.0f;
    float pan = 0.0f, semis = 0.0f; // solo para mostrar en la UI

    double readPosition() const { return start + offset; }

    void process (const RingView& ring, const WindowTable& win, float& outL, float& outR)
    {
        const float p = (float) age / (float) length;
        const float edge = juce::jmin (1.0f, juce::jmin (p, 1.0f - p) * invHalfAlpha);
        const float w = win.t[(int) (juce::jmax (0.0f, edge) * WindowTable::n)] * fade;

        float l = ring.read (0, start + offset);
        float r = ring.read (1, start + offset);

        if (loopLen > 0.0 && offset < loopFade) // crossfade en la costura del bucle
        {
            const float t = (float) (offset / loopFade);
            l = l * t + ring.read (0, start + loopLen + offset) * (1.0f - t);
            r = r * t + ring.read (1, start + loopLen + offset) * (1.0f - t);
        }

        outL += l * w * gainL;
        outR += r * w * gainR;

        offset += rate;
        if (loopLen > 0.0)
        {
            while (offset >= loopLen) offset -= loopLen;
            while (offset < 0.0)      offset += loopLen;
        }

        fade -= fadeStep;
        if (++age >= length || fade <= 0.0f)
            active = false;
    }
};
