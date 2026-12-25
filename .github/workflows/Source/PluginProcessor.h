#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Effects.h"
#include "GranularEngine.h"
#include "Modulation.h"

class GranularProcessor : public juce::AudioProcessor
{
public:
    static constexpr int chunk = 32; // control rate

    GranularProcessor();

    void prepareToPlay (double sampleRate, int blockSize) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    juce::AudioProcessorParameter* getBypassParameter() const override;
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 16.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState state;
    GranularEngine engine;
    juce::ValueTree abSlot[2];   // comparación A/B (dura mientras el proyecto está abierto)
    int abActive = 0;
    std::atomic<float> level { 0.0f };
    std::array<std::atomic<float>, Dest::count> modOut {}; // valores tras modulación, para la UI

private:
    float raw (const std::atomic<float>* p) const { return p->load (std::memory_order_relaxed); }

    double hostRate = 44100.0;
    Modulation mod;
    EffectsChain fx;
    juce::SmoothedValue<float> mix, gain, bypassGain;

    // Limitador suave: transparente por debajo de -2 dBFS, nunca pasa de 0 dBFS
    static float softLimit (float x)
    {
        constexpr float t = 0.8f;
        const float a = std::abs (x);
        if (a <= t) return x;
        const float y = t + (1.0f - t) * std::tanh ((a - t) / (1.0f - t));
        return x < 0 ? -y : y;
    }

    std::atomic<float> *mode, *bufferSec, *freeze, *layers, *division, *trigger, *sens,
        *quantize, *scale, *root, *spatMode, *filterType, *filterOn, *delayOn, *fx3Type, *fx3On, *delaySync, *delayDiv, *delayPing, *bypass;
};
