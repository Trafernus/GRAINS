#include "PluginProcessor.h"
#include "PluginEditor.h"

GranularProcessor::GranularProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "PARAMS", Params::createLayout()),
      mod (state)
{
    auto get = [this] (const char* id) { return state.getRawParameterValue (id); };
    mode = get ("mode"); bufferSec = get ("bufferSec"); freeze = get ("freeze"); layers = get ("layers");
    division = get ("division"); trigger = get ("trigger"); sens = get ("transSens");
    quantize = get ("quantize"); scale = get ("scale"); root = get ("root"); spatMode = get ("spatMode");
    filterType = get ("filterType"); filterOn = get ("filterOn"); delayOn = get ("delayOn");
    fx3Type = get ("fx3Type"); fx3On = get ("fx3On");
    delaySync = get ("delaySync"); delayDiv = get ("delayDiv");
    delayPing = get ("delayPing"); bypass = get ("bypass");
}

bool GranularProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    const auto in = l.getMainInputChannelSet();
    return (out == juce::AudioChannelSet::stereo() && (in == out || in == juce::AudioChannelSet::mono()))
        || (out == juce::AudioChannelSet::mono() && in == out);
}

void GranularProcessor::prepareToPlay (double sampleRate, int)
{
    hostRate = sampleRate;
    engine.prepare (sampleRate);
    mod.prepare (sampleRate);
    fx.prepare (sampleRate, chunk);
    mix.reset (sampleRate, 0.02);
    gain.reset (sampleRate, 0.02);
    bypassGain.reset (sampleRate, 0.03);
    bypassGain.setCurrentAndTargetValue (raw (bypass) > 0.5f ? 0.0f : 1.0f);
    mix.setCurrentAndTargetValue (raw (state.getRawParameterValue ("mix")));
    gain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (raw (state.getRawParameterValue ("output"))));
}

void GranularProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples();
    const int numIn = getTotalNumInputChannels(), numOut = getTotalNumOutputChannels();
    if (total == 0 || numOut == 0) return;

    Transport transport;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition())
        {
            if (auto bpm = pos->getBpm()) transport.bpm = juce::jmax (20.0, *bpm);
            if (auto ppq = pos->getPpqPosition()) { transport.ppq = *ppq; transport.playing = pos->getIsPlaying(); }
        }

    float peak = 0.0f;
    float inL[chunk], inR[chunk], wetL[chunk], wetR[chunk];

    for (int start = 0; start < total; start += chunk)
    {
        const int n = juce::jmin (chunk, total - start);
        juce::FloatVectorOperations::copy (inL, buffer.getReadPointer (0, start), n);
        juce::FloatVectorOperations::copy (inR, buffer.getReadPointer (numIn > 1 ? 1 : 0, start), n);
        mod.update (inL, inR, n);

        GrainParams g;
        g.mode = (int) raw (mode);
        g.bufferSec = raw (bufferSec);
        g.position = mod.get (Dest::position);       g.sizeMs = mod.get (Dest::size);
        g.density = mod.get (Dest::density);         g.coarse = mod.get (Dest::coarse);
        g.fine = mod.get (Dest::fine);               g.sprayPos = mod.get (Dest::sprayPos);
        g.sprayPitch = mod.get (Dest::sprayPitch);   g.sprayPan = mod.get (Dest::sprayPan);
        g.pan = mod.get (Dest::pan);                 g.gain = mod.get (Dest::grainGain);
        g.shape = mod.get (Dest::shape);             g.detuneCents = mod.get (Dest::detune);
        g.layerOffsetMs = mod.get (Dest::layerOffset);
        g.spatRate = mod.get (Dest::spatRate);       g.spatDepth = mod.get (Dest::spatDepth);
        g.freezeStart = mod.get (Dest::freezeStart); g.freezeEnd = mod.get (Dest::freezeEnd);
        g.quantize = raw (quantize) > 0.5f;
        g.scale = (int) raw (scale);                 g.root = (int) raw (root);
        g.freeze = raw (freeze) > 0.5f;
        g.layers = (int) raw (layers);
        g.division = (int) raw (division);           g.trigger = (int) raw (trigger);
        g.transientSens = raw (sens);
        g.spatMode = (int) raw (spatMode);

        Transport t = transport;
        t.ppq += start * t.bpm / (60.0 * hostRate);
        g.reverse = mod.get (Dest::reverse);         g.probability = mod.get (Dest::probability);
        g.octave = mod.get (Dest::octave);           g.feedback = mod.get (Dest::feedback);
        g.scan = mod.get (Dest::scan);
        engine.process (inL, inR, wetL, wetR, n, g, t);

        FxParams f;
        f.filterType = (int) raw (filterType);  f.fx3Type = (int) raw (fx3Type);
        f.filterOn = raw (filterOn) > 0.5f;     f.delayOn = raw (delayOn) > 0.5f; f.delayPing = raw (delayPing) > 0.5f;  f.fx3On = raw (fx3On) > 0.5f;
        f.cutoff = mod.get (Dest::cutoff);      f.reso = mod.get (Dest::reso);     f.filterMix = mod.get (Dest::filterMix);
        f.delayMs = mod.get (Dest::delayTime);  f.feedback = mod.get (Dest::delayFb); f.delayMix = mod.get (Dest::delayMix);
        f.amount = mod.get (Dest::fx3Amount);   f.tone = mod.get (Dest::fx3Tone);  f.fx3Mix = mod.get (Dest::fx3Mix);
        if (raw (delaySync) > 0.5f)
            f.delayMs = (float) juce::jmin (2000.0, GranularEngine::divisionInQuarters ((int) raw (delayDiv)) * 60000.0 / t.bpm);
        fx.process (wetL, wetR, n, f);

        for (int d = 0; d < Dest::count; ++d)
            modOut[(size_t) d].store (mod.get ((Dest::ID) d), std::memory_order_relaxed);

        mix.setTargetValue (mod.get (Dest::mix));
        bypassGain.setTargetValue (raw (bypass) > 0.5f ? 0.0f : 1.0f);
        const float width = mod.get (Dest::width);
        gain.setTargetValue (juce::Decibels::decibelsToGain (mod.get (Dest::output)));

        float* outL = buffer.getWritePointer (0, start);
        float* outR = numOut > 1 ? buffer.getWritePointer (1, start) : nullptr;
        for (int i = 0; i < n; ++i)
        {
            // Mezcla de potencia constante: sin hueco de volumen a mitad del dial
            const float m = mix.getNextValue() * bypassGain.getNextValue(), v = gain.getNextValue();
            const float gw = std::sin (m * juce::MathConstants<float>::halfPi);
            const float gd = std::cos (m * juce::MathConstants<float>::halfPi);
            float wl = wetL[i], wr = wetR[i];
            const float mid = 0.5f * (wl + wr), side = 0.5f * (wl - wr) * width; // anchura solo del procesado
            wl = mid + side; wr = mid - side;
            const float l = softLimit ((inL[i] * gd + wl * gw) * v);
            const float r = softLimit ((inR[i] * gd + wr * gw) * v);
            if (outR != nullptr) { outL[i] = l; outR[i] = r; }
            else                   outL[i] = 0.5f * (l + r);
            peak = juce::jmax (peak, std::abs (l), std::abs (r));
        }
    }
    level.store (peak, std::memory_order_relaxed);
}

void GranularProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = state.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void GranularProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (state.state.getType()))
            state.replaceState (juce::ValueTree::fromXml (*xml));
}



juce::AudioProcessorParameter* GranularProcessor::getBypassParameter() const { return state.getParameter ("bypass"); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GranularProcessor(); }
