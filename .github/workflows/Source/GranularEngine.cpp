#include "GranularEngine.h"

void GranularEngine::prepare (double sampleRate)
{
    sr = sampleRate;
    // 16 s visibles + 8 s de margen; múltiplo de binSize
    capacity = ((int) (sr * (maxBufferSec + 8.0f)) / binSize) * binSize;
    numBins = capacity / binSize;
    ring.setSize (2, capacity + RingView::guard);
    bins.reset (new std::atomic<float>[(size_t) numBins]);
    reset();
}

void GranularEngine::reset()
{
    ring.clear();
    for (int i = 0; i < numBins; ++i) bins[(size_t) i] = 0.0f;
    for (auto& g : grains)  g.active = false;
    for (auto& m : infos) m.x = -1.0f;
    scanPos = 0.0;
    head = 0; clock = 0; untilNext = 0; lastStep = -1;
    writeRamp = 1.0f; wasFrozen = false; runningPeak = 0;
    fastEnv = slowEnv = 0; onsetCount = onsetWrite = 0;
    spawned = 0;
    lastOut[0] = lastOut[1] = 0;
    for (int c = 0; c < 2; ++c) fbLp[c] = fbHp[c] = dc[c] = 0.0f;
    spatial.reset();
}

double GranularEngine::divisionInQuarters (int i)
{
    static constexpr double q[] = { 1.5, 1.0, 2.0 / 3.0,          // 1/4 D, 1/4, 1/4 T
                                    0.75, 0.5, 1.0 / 3.0,         // 1/8
                                    0.375, 0.25, 1.0 / 6.0,       // 1/16
                                    0.1875, 0.125, 1.0 / 12.0 };  // 1/32
    return q[juce::jlimit (0, 11, i)];
}

int GranularEngine::activeCount() const
{
    int n = 0;
    for (auto& g : grains) n += g.active ? 1 : 0;
    return n;
}

void GranularEngine::process (const float* inL, const float* inR, float* outL, float* outR,
                              int numSamples, const GrainParams& p, const Transport& t)
{
    if (p.freeze != wasFrozen)
    {
        // Funde los granos vivos para que no crucen el cabezal de escritura
        const float step = 1.0f / (float) (0.005 * sr);
        for (auto& g : grains) g.fadeStep = step;
        if (! p.freeze) writeRamp = 0.0f;
        wasFrozen = p.freeze;
    }

    const bool rhythmic = p.mode == 2;
    const double ppqPerSample = t.bpm / (60.0 * sr);
    const double div = divisionInQuarters (p.division);
    float* ringL = ring.getWritePointer (0);
    float* ringR = ring.getWritePointer (1);
    const RingView view { { ringL, ringR }, capacity };
    const float fbA = 1.0f - std::exp (-6.2831853f * 7000.0f / (float) sr);
    const float fastCoef = (float) std::exp (-1.0 / (0.002 * sr));
    const float slowCoef = (float) std::exp (-1.0 / (0.08 * sr));
    const float ratio = 4.0f - 2.7f * p.transientSens;
    const long long refractory = (long long) (0.07 * sr);

    for (int i = 0; i < numSamples; ++i)
    {
        const float l = inL[i], r = inR[i];

        if (! p.freeze)
        {
            writeRamp = juce::jmin (1.0f, writeRamp + 1.0f / 512.0f);
            // Realimentación filtrada (sin graves ni agudos extremos) y saturada suave
            float fbv[2];
            for (int c = 0; c < 2; ++c)
            {
                fbLp[c] += fbA * (lastOut[c] - fbLp[c]);
                fbHp[c] += 0.003f * (fbLp[c] - fbHp[c]);
                fbv[c] = std::tanh (fbLp[c] - fbHp[c]);
            }
            ringL[head] += writeRamp * (l + p.feedback * fbv[0] - ringL[head]);
            ringR[head] += writeRamp * (r + p.feedback * fbv[1] - ringR[head]);
            if (head < RingView::guard) { ringL[capacity + head] = ringL[head]; ringR[capacity + head] = ringR[head]; }

            if (head % binSize == 0) runningPeak = 0.0f;
            runningPeak = juce::jmax (runningPeak, std::abs (ringL[head]), std::abs (ringR[head]));
            bins[(size_t) (head / binSize)].store (runningPeak, std::memory_order_relaxed);
        }

        // Detector de transitorios (envolvente rápida vs. lenta)
        const float mag = 0.5f * (std::abs (l) + std::abs (r));
        fastEnv = mag + fastCoef * (fastEnv - mag);
        slowEnv = mag + slowCoef * (slowEnv - mag);
        bool onset = false;
        const long long last = onsetCount > 0 ? onsets[(size_t) ((onsetWrite + 15) % 16)] : -refractory;

        if (fastEnv > 0.02f && fastEnv > slowEnv * ratio && clock - last >= refractory)
        {
            onset = true;
            if (! p.freeze)
            {
                onsets[(size_t) onsetWrite] = clock;
                onsetWrite = (onsetWrite + 1) % 16;
                onsetCount = juce::jmin (16, onsetCount + 1);
            }
        }

        bool fire = false;
        if (rhythmic && p.trigger == 1)
            fire = onset;
        else if (rhythmic && t.playing)
        {
            const auto step = (long long) std::floor ((t.ppq + i * ppqPerSample) / div + 1.0e-7);
            fire = step != lastStep;
            lastStep = step;
        }
        else
        {
            if (untilNext <= 0.0)
            {
                fire = true;
                if (rhythmic)
                    untilNext += div / ppqPerSample;
                else
                {
                    const double hz = p.density * (p.mode == 1 ? 2.0 : 1.0);
                    untilNext += sr / hz * (0.85 + 0.3 * rng.nextDouble()); // jitter anti "peine"
                }
            }
            untilNext -= 1.0;
        }

        if (fire) trigger (p, t);

        float sumL = 0.0f, sumR = 0.0f;
        for (auto& g : grains)
            if (g.active) g.process (view, window, sumL, sumR);

        // Bloqueo de continua: un grano con DC provoca clics y empuja el limitador
        dc[0] += 0.0004f * (sumL - dc[0]);
        dc[1] += 0.0004f * (sumR - dc[1]);
        sumL -= dc[0]; sumR -= dc[1];

        outL[i] = lastOut[0] = sumL;
        outR[i] = lastOut[1] = sumR;

        if (! p.freeze) head = (head + 1) % capacity;
        ++clock;
    }

    scanPos += p.scan * 0.25 * numSamples / sr; // 1.0 = recorre el 25% del buffer por segundo
    scanPos -= std::floor (scanPos);
    effPos = juce::jlimit (0.0f, 1.0f, (float) std::fmod (p.position + scanPos, 1.0));
    spatial.advance (numSamples, sr, p.spatRate);
    uiHead = head;
    uiWindow = (int) (p.bufferSec * sr);
    publishMarkers();
}

void GranularEngine::trigger (const GrainParams& p, const Transport& t)
{
    const int layers = p.mode == 1 ? juce::jlimit (1, 8, p.layers) : 1;
    const double W = p.bufferSec * sr;
    const double sizeSamples = p.sizeMs * 0.001 * sr * (p.mode == 1 ? 1.5 : 1.0);
    const float overlap = p.mode == 2 ? 1.0f
                        : p.density * (p.mode == 1 ? 2.0f : 1.0f) * (float) (sizeSamples / sr);
    const float norm = p.gain / std::sqrt ((float) layers * juce::jmax (1.0f, overlap * 0.5f));
    if (rng.nextFloat() >= p.probability) return;

    auto bipolar = [this] { return rng.nextFloat() * 2.0f - 1.0f; };

    for (int layer = 0; layer < layers; ++layer)
    {
        GrainVoice* g = nullptr;
        for (auto& v : grains)
            if (! v.active) { g = &v; break; }
        if (g == nullptr) return; // pool lleno: se omite, sin robo de voces

        // Pitch: coarse + spray -> cuantizar -> fine y detune
        float semis = p.coarse + p.sprayPitch * bipolar();
        if (p.quantize) semis = Quantizer::quantize (semis, p.scale, p.root);
        const float spread = layers > 1 ? 2.0f * (float) layer / (float) (layers - 1) - 1.0f : 0.0f;
        semis += (p.fine + spread * p.detuneCents) / 100.0f;
        if (rng.nextFloat() < p.octave) semis += 12.0f;
        const double speed = std::pow (2.0, juce::jlimit (-36.0f, 36.0f, semis) / 12.0);
        const bool backwards = rng.nextFloat() < p.reverse;
        const double rate = backwards ? -speed : speed;

        double length = juce::jmax (32.0, sizeSamples);
        if (backwards) length = juce::jmin (length, 7.0 * sr / (1.0 + speed)); // cabe en el margen
        const float basePos = (float) std::fmod (p.position + scanPos, 1.0);
        float pos = juce::jlimit (0.0f, 1.0f, basePos + p.sprayPos * bipolar());
        const double layerShift = layer * p.layerOffsetMs * 0.001 * sr;

        g->loopLen = 0.0;
        g->offset = 0.0;

        if (p.freeze)
        {
            const double a = juce::jmin (p.freezeStart, p.freezeEnd) * W;
            const double b = juce::jmax (p.freezeStart, p.freezeEnd) * W;
            const double regionLen = juce::jmax (0.02 * sr, b - a);
            const double xf = juce::jmin (0.01 * sr, regionLen * 0.25);
            g->loopLen = regionLen - xf;
            g->loopFade = xf;
            g->start = head - W + a;

            double off = pos * g->loopLen;
            if (p.mode == 2 && p.trigger == 0)
            {
                const double step = divisionInQuarters (p.division) * 60.0 / t.bpm * sr;
                off = std::floor (off / step) * step;
            }
            g->offset = std::fmod (off + layerShift, g->loopLen);
        }
        else
        {
            // El grano nunca debe adelantar al cabezal de escritura
            if (rate > 1.0) length = juce::jmin (length, (W - 8.0) / (rate - 1.0));
            const double minDelay = juce::jmax (0.0, (rate - 1.0) * length) + 4.0;
            double delay = (1.0 - pos) * W + layerShift;

            if (p.mode == 2 && p.trigger == 0)      // ajuste a rejilla
            {
                const double step = divisionInQuarters (p.division) * 60.0 / t.bpm * sr;
                delay = std::round (delay / step) * step;
                while (delay < minDelay) delay += step;
            }
            else if (p.mode == 2 && onsetCount > 0) // ajuste a transitorios
            {
                const int back = juce::roundToInt ((1.0f - pos) * (float) (onsetCount - 1));
                delay = (double) (clock - onsets[(size_t) ((onsetWrite + 15 - back) % 16)]) + 0.003 * sr;
                delay = juce::jmin (delay, W);
            }

            if (backwards && p.mode == 2 && p.trigger == 1) // invierte el mismo corte
                delay -= length * speed;

            delay = juce::jlimit (minDelay, juce::jmax (minDelay, W), delay);
            g->start = head - delay;
        }

        const auto sp = spatial.next (p.spatMode, p.spatDepth, p.pan, p.sprayPan, rng);
        const float angle = (sp.pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
        g->gainL = norm * sp.gain * std::cos (angle) * juce::MathConstants<float>::sqrt2;
        g->gainR = norm * sp.gain * std::sin (angle) * juce::MathConstants<float>::sqrt2;
        g->rate = rate;
        g->pan = sp.pan;
        g->semis = juce::jlimit (-36.0f, 36.0f, semis);
        g->age = 0;
        g->length = (int) juce::jmax (32.0, length);
        g->invHalfAlpha = 2.0f / juce::jlimit (0.02f, 1.0f, p.shape);
        g->fade = 1.0f;
        g->fadeStep = 0.0f;
        g->active = true;
        ++spawned;
    }
}

void GranularEngine::publishMarkers()
{
    const double W = juce::jmax (1, uiWindow.load());
    for (size_t i = 0; i < grains.size(); ++i)
    {
        const auto& g = grains[i];
        auto& out = infos[i];
        if (! g.active) { out.x.store (-1.0f, std::memory_order_relaxed); continue; }

        double behind = std::fmod (head - g.readPosition(), (double) capacity);
        if (behind < 0) behind += capacity;
        out.x.store ((float) juce::jlimit (0.0, 1.0, 1.0 - behind / W), std::memory_order_relaxed);
        out.w.store ((float) (g.length / W) * (g.rate < 0.0 ? -1.0f : 1.0f), std::memory_order_relaxed);
        out.semis.store (g.semis, std::memory_order_relaxed);
        out.pan.store (g.pan, std::memory_order_relaxed);
        out.prog.store ((float) g.age / (float) g.length, std::memory_order_relaxed);
    }
}

float GranularEngine::peak (float x) const
{
    if (numBins == 0) return 0.0f;
    int idx = uiHead.load() - (int) ((1.0f - x) * (float) uiWindow.load());
    idx = ((idx % capacity) + capacity) % capacity;
    return bins[(size_t) (idx / binSize)].load (std::memory_order_relaxed);
}
