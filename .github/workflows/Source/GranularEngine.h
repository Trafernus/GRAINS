#pragma once
#include <array>
#include <atomic>
#include <memory>
#include "GrainVoice.h"
#include "Quantizer.h"
#include "Spatializer.h"

struct GrainParams
{
    int mode = 0;                 // 0 Classic, 1 Texture, 2 Rhythmic
    float bufferSec = 4, position = 0.85f, sizeMs = 120, density = 20;
    float coarse = 0, fine = 0, sprayPos = 0, sprayPitch = 0, sprayPan = 0;
    float pan = 0, gain = 1, shape = 1;
    bool quantize = false;
    int scale = 0, root = 0;
    bool freeze = false;
    float freezeStart = 0.5f, freezeEnd = 1.0f;
    int layers = 3;
    float detuneCents = 12, layerOffsetMs = 30;
    int division = 4, trigger = 0; // trigger: 0 Grid, 1 Transient
    float transientSens = 0.5f;
    int spatMode = 0;
    float reverse = 0, probability = 1, octave = 0, feedback = 0;
    float spatRate = 0.5f, spatDepth = 0.5f;
};

struct Transport { double bpm = 120.0, ppq = 0.0; bool playing = false; };

class GranularEngine
{
public:
    static constexpr int maxGrains = 128;
    static constexpr int binSize = 256;
    static constexpr float maxBufferSec = 16.0f;

    void prepare (double sampleRate);
    void reset();

    // Graba `in` y escribe la nube en `out` (reemplaza). Sin asignaciones ni locks.
    void process (const float* inL, const float* inR, float* outL, float* outR,
                  int numSamples, const GrainParams&, const Transport&);

    static double divisionInQuarters (int index);

    // Lectura segura desde la UI
    float peak (float x) const;               // x: 0 = más antiguo, 1 = más reciente
    float marker (int i) const { return markers[(size_t) i].load (std::memory_order_relaxed); }
    int spawnCount() const     { return spawned.load(); }
    int activeCount() const;

private:
    void trigger (const GrainParams&, const Transport&);
    void publishMarkers();

    double sr = 44100.0;
    int capacity = 0, numBins = 0, head = 0;
    juce::AudioBuffer<float> ring;
    std::unique_ptr<std::atomic<float>[]> bins;
    std::array<GrainVoice, maxGrains> grains;
    std::array<std::atomic<float>, maxGrains> markers;
    std::atomic<int> spawned { 0 }, uiHead { 0 }, uiWindow { 1 };

    WindowTable window;
    Spatializer spatial;
    juce::Random rng;

    double untilNext = 0.0;
    long long lastStep = -1, clock = 0;
    bool wasFrozen = false;
    float writeRamp = 1.0f, runningPeak = 0.0f;

    float lastOut[2] {};
    float fastEnv = 0, slowEnv = 0;
    std::array<long long, 16> onsets {};
    int onsetCount = 0, onsetWrite = 0;
};
