#pragma once
#include "Parameters.h"
#include "PresetLevels.h"

// Presets de fábrica. Cada uno es texto "parametro=valor ..." sobre los valores por
// defecto. Los parámetros de modulación usan el sufijo de la matriz:
// <destino>_lfoDepth / _lfoRate / _lfoShape (0 Sine, 1 Tri, 2 Saw, 3 Square, 4 S&H),
// <destino>_m1.._m4 (macros) y <destino>_env.
// Opciones: division 0..11 (1/4D .. 1/32T), scale 0 Chrom, 1 Maj, 2 Min, 3 Dor, 4 Phr,
// 5 HarmMin, 6 MajPent, 7 MinPent. spatMode 0 Fijo, 1 Barrido, 2 Circular, 3 Azar, 4 Ping-pong.
// fx3Type 0 Hall, 1 Drive, 2 Plate, 3 Room. filterType 0 LP, 1 HP, 2 BP.
namespace Presets
{
    struct Value { juce::String id; float v; };
    struct Preset { const char* category; const char* name; std::vector<Value> values; };

    struct Row { const char* category; const char* name; const char* spec; };

    inline const Row* rows (int& count)
    {
        static const Row table[] = {
          { "Init", "Init", "" },
          { "Pads", "Soft Cloud", "mode=1 size=450 density=12 sprayPos=0.08 layers=3 detune=14 layerOffset=40 fx3Mix=0.35 fx3Amount=0.7 mix=0.7 spatMode=2 spatRate=0.2 spatDepth=0.5 position_lfoDepth=0.25 position_lfoRate=0.07" },
          { "Pads", "Glass Choir", "mode=1 layers=6 detune=22 size=700 density=8 octave=0.25 spatMode=2 spatRate=0.15 spatDepth=0.7 fx3Mix=0.4 fx3Amount=0.85 mix=0.8" },
          { "Pads", "Warm Drift", "mode=1 size=600 density=10 coarse=-12 cutoff=4500 reso=0.9 fx3Mix=0.3 mix=0.75 scan=0.1" },
          { "Pads", "Octave Shimmer", "mode=1 octave=0.5 size=350 feedback=0.45 fx3Mix=0.5 fx3Amount=0.9 fx3Tone=0.4 mix=0.65" },
          { "Pads", "Slow Scan", "mode=1 scan=0.2 size=420 density=14 sprayPos=0.04 fx3Mix=0.4 mix=0.7" },
          { "Pads", "Minor Dream", "mode=1 quantize=1 scale=2 sprayPitch=7 size=500 density=9 layers=4 detune=10 fx3Mix=0.45 mix=0.75 delayMix=0.2 delayTime=420 delayFb=0.45 delayPing=1" },
          { "Pads", "Dorian Float", "mode=1 quantize=1 scale=3 root=2 sprayPitch=9 size=650 density=7 layers=5 fx3Mix=0.5 mix=0.8" },
          { "Pads", "Pentatonic Rain", "quantize=1 scale=7 sprayPitch=12 size=180 density=14 fx3Type=2 fx3Mix=0.35 mix=0.7 sprayPan=0.9" },
          { "Pads", "Evolving Pad", "mode=1 size=500 density=10 position_lfoDepth=0.5 position_lfoRate=0.05 size_lfoDepth=0.3 size_lfoRate=0.09 spatMode=3 fx3Mix=0.4 mix=0.75" },
          { "Pads", "Heavenly Wash", "mode=1 octave=0.35 coarse=7 size=800 density=6 layers=7 detune=26 fx3Amount=0.95 fx3Mix=0.6 mix=0.85 cutoff=9000" },
          { "Textures", "Frozen Cloud", "size=300 density=30 sprayPos=0.12 fx3Mix=0.25 mix=0.8" },
          { "Textures", "Granular Snow", "size=40 density=60 sprayPos=0.25 shape=0.6 cutoff=7000 mix=0.6 sprayPan=1" },
          { "Textures", "Dust", "size=18 density=45 shape=0.15 sprayPos=0.4 filterType=1 cutoff=600 reso=0.9 mix=0.55" },
          { "Textures", "Smeared", "size=900 density=4 sprayPos=0.05 mix=0.7 fx3Mix=0.35" },
          { "Textures", "Tape Wash", "coarse=-5 size=250 density=22 feedback=0.35 delayMix=0.25 delayTime=380 fx3Type=1 fx3Amount=0.25 fx3Mix=0.35 shape=0.8" },
          { "Textures", "Metallic Rain", "size=25 density=50 sprayPitch=12 quantize=1 scale=7 shape=0.4 fx3Type=2 fx3Mix=0.3 mix=0.7" },
          { "Textures", "Swarm", "mode=1 layers=8 size=120 density=35 detune=35 layerOffset=80 sprayPos=0.15 mix=0.7" },
          { "Textures", "Breathing", "size=350 density=12 size_lfoDepth=0.6 size_lfoRate=0.25 density_lfoDepth=0.3 density_lfoRate=0.19 mix=0.7 fx3Mix=0.3" },
          { "Vocals", "Ghost Double", "size=90 density=35 fine=8 position=0.98 sprayPan=0.8 mix=0.35 fx3Type=3 fx3Mix=0.2" },
          { "Vocals", "Reverse Tail", "reverse=1 size=500 density=6 fx3Mix=0.4 mix=0.45 delayMix=0.15" },
          { "Vocals", "Minor Harmony", "quantize=1 scale=2 coarse=3 size=160 density=25 mix=0.45 sprayPan=0.6" },
          { "Vocals", "Vocal Octaves", "octave=0.5 size=140 density=28 mix=0.4 fx3Mix=0.2 fx3Type=2" },
          { "Vocals", "Choir Maker", "mode=1 layers=6 detune=15 size=300 density=16 quantize=1 scale=1 sprayPitch=7 fx3Mix=0.4 mix=0.6" },
          { "Vocals", "Stutter Gate", "mode=2 division=7 size=70 probability=0.7 position=0.97 sprayPos=0.02 mix=0.6" },
          { "Vocals", "Telephone Ghost", "filterType=2 cutoff=1600 reso=1.4 size=80 density=30 mix=0.5 fx3Type=1 fx3Amount=0.2 fx3Mix=0.3 sprayPan=0.5" },
          { "Vocals", "Whisper Cloud", "size=60 density=50 sprayPos=0.1 shape=0.5 cutoff=5000 mix=0.55 fx3Mix=0.35 fx3Amount=0.8 position=0.9" },
          { "Rhythm", "1/16 Chop", "mode=2 division=7 size=90 sprayPos=0.2 shape=0.3 mix=0.7" },
          { "Rhythm", "Triplet Bounce", "mode=2 division=8 size=110 spatMode=4 spatDepth=0.8 delayMix=0.25 delaySync=1 delayDiv=4" },
          { "Rhythm", "Transient Stutter", "mode=2 trigger=1 size=180 reverse=0.3 mix=0.7" },
          { "Rhythm", "Half Chance", "mode=2 division=4 probability=0.5 size=220 octave=0.25 delayMix=0.3 delaySync=1 delayDiv=4" },
          { "Rhythm", "Tight 1/32", "mode=2 division=10 size=45 sprayPitch=5 quantize=1 scale=7 mix=0.6" },
          { "Rhythm", "Dotted Echo", "mode=2 division=3 size=300 delayMix=0.35 delaySync=1 delayDiv=3 delayFb=0.5 delayPing=1 fx3Mix=0.2 mix=0.6" },
          { "Rhythm", "Reverse Hits", "mode=2 trigger=1 reverse=1 size=260 position=0.9 mix=0.6 fx3Type=2 fx3Mix=0.3 transSens=0.6" },
          { "Rhythm", "Pitch Ladder", "mode=2 division=7 quantize=1 scale=2 sprayPitch=12 size=100 probability=0.85 mix=0.6" },
          { "Rhythm", "Gated Wash", "mode=2 division=4 size=400 shape=0.2 fx3Mix=0.45 fx3Amount=0.8 mix=0.7" },
          { "Rhythm", "Drum Smear", "mode=2 trigger=1 size=120 sprayPos=0.3 feedback=0.3 mix=0.55 transSens=0.45" },
          { "Urban", "Perreo Chop", "mode=2 division=7 size=75 position=0.9 sprayPos=0.08 probability=0.8 shape=0.3 delayMix=0.15 delaySync=1 delayDiv=3 mix=0.55" },
          { "Urban", "Dembow Stutter", "mode=2 division=3 size=140 probability=0.75 reverse=0.15 mix=0.6 spatMode=4 spatDepth=0.5" },
          { "Urban", "Trap Roll", "mode=2 division=10 size=40 position=0.97 probability=0.9 sprayPitch=2 mix=0.55" },
          { "Urban", "Vocal Chop Gate", "mode=2 division=7 size=110 shape=0.3 quantize=1 scale=7 sprayPitch=7 mix=0.6 fx3Type=3 fx3Mix=0.25" },
          { "Urban", "Latin Ghost", "size=200 density=22 coarse=-12 delayMix=0.2 delaySync=1 delayDiv=4 fx3Mix=0.3 fx3Type=2 mix=0.5" },
          { "Urban", "Reggaeton Riser", "scan=0.6 octave=0.6 density=40 size=100 cutoff=2500 cutoff_lfoDepth=0.7 cutoff_lfoRate=0.15 feedback=0.4 fx3Mix=0.4 mix=0.7" },
          { "Urban", "Hook Haze", "mode=1 size=500 density=10 quantize=1 scale=2 root=9 sprayPitch=5 layers=4 fx3Mix=0.45 mix=0.65" },
          { "Urban", "808 Grain Sub", "coarse=-12 size=180 density=18 cutoff=900 reso=1.2 mix=0.5 fx3Type=1 fx3Amount=0.35 fx3Mix=0.4 sprayPos=0.01" },
          { "Bass", "Sub Cloud", "coarse=-12 mode=1 size=300 density=14 cutoff=600 mix=0.55 layers=3 detune=8" },
          { "Bass", "Growl Grains", "coarse=-5 size=30 density=70 shape=0.3 fx3Type=1 fx3Amount=0.7 fx3Mix=0.5 cutoff=2000 cutoff_lfoDepth=0.5 cutoff_lfoRate=0.5 mix=0.6" },
          { "Bass", "Octave Down Wide", "coarse=-12 size=200 density=25 mix=0.5 sprayPan=0.5 width=1.4" },
          { "Bass", "Slow Throb", "coarse=-7 mode=1 size=500 density=9 size_lfoDepth=0.4 size_lfoRate=0.2 cutoff=1200 mix=0.6" },
          { "FX", "Infinite Feedback", "size=300 density=14 feedback=0.85 sprayPos=0.15 delayMix=0.2 mix=0.6" },
          { "FX", "Octave Down", "coarse=-12 size=200 density=25 cutoff=2500 mix=0.5" },
          { "FX", "Broken Tape", "coarse=-2 reverse=0.25 probability=0.7 sprayPitch=0.6 size=140 fx3Type=1 fx3Amount=0.3 fx3Mix=0.5" },
          { "FX", "Wide Orbit", "spatMode=2 spatRate=0.6 spatDepth=1 size=150 density=30 mix=0.6 width=1.5" },
          { "FX", "Pitch Riser", "coarse=7 coarse_lfoDepth=0.5 coarse_lfoRate=0.1 coarse_lfoShape=2 size=150 density=30 fx3Mix=0.3 mix=0.7" },
          { "FX", "Downlifter", "coarse=-7 coarse_lfoDepth=0.5 coarse_lfoRate=0.1 coarse_lfoShape=2 size=200 density=22 fx3Mix=0.3 mix=0.7" },
          { "FX", "Glitch Lab", "mode=2 division=9 sprayPos=0.4 sprayPitch=12 reverse=0.4 probability=0.7 size=50 mix=0.65" },
          { "FX", "Alien Choir", "quantize=1 scale=5 sprayPitch=12 size=250 mode=1 layers=5 detune=30 fx3Mix=0.4 mix=0.7" },
          { "Lo-Fi", "Dark Grain", "size=35 density=45 shape=0.15 cutoff=1800 reso=1.4 fx3Type=1 fx3Mix=0.6 mix=0.6" },
          { "Lo-Fi", "Cassette Cloud", "coarse=-1 fine=-20 size=220 density=18 cutoff=5500 delayMix=0.2 delayTime=300 fx3Type=1 fx3Amount=0.15 fx3Mix=0.3 mix=0.6 position_lfoDepth=0.1 position_lfoRate=0.2" },
          { "Lo-Fi", "Crushed Dust", "size=22 density=55 shape=0.1 sprayPos=0.3 fx3Type=1 fx3Amount=0.6 fx3Mix=0.5 cutoff=4000 mix=0.55" },
          { "Lo-Fi", "Vinyl Haze", "size=150 density=28 cutoff=6500 fx3Type=3 fx3Mix=0.35 mix=0.5 sprayPos=0.05" },
          { "Lo-Fi", "Tape Drift", "scan=0.08 coarse=-3 size=300 density=15 fine_lfoDepth=0.15 fine_lfoRate=0.3 cutoff=4000 mix=0.6 delayMix=0.18" },
          { "Lo-Fi", "Bit of Warmth", "size=250 density=20 fx3Type=1 fx3Amount=0.3 fx3Mix=0.35 cutoff=7000 mix=0.45" },
          { "Ambient", "Cathedral", "mode=1 size=800 density=6 fx3Amount=1 fx3Mix=0.7 mix=0.8 layers=4" },
          { "Ambient", "Deep Space", "coarse=-12 octave=0.3 size=700 density=7 feedback=0.55 fx3Mix=0.6 fx3Amount=0.95 delayMix=0.3 delayPing=1 delayTime=620 delayFb=0.5 mix=0.8" },
          { "Ambient", "Plate Bloom", "fx3Type=2 fx3Amount=0.8 fx3Mix=0.55 size=260 density=16 mix=0.65" },
          { "Ambient", "Night Garden", "mode=1 quantize=1 scale=6 sprayPitch=12 size=450 density=9 layers=5 fx3Mix=0.5 mix=0.75 spatMode=2" },
          { "Ambient", "Aurora", "scan=0.12 mode=1 octave=0.4 layers=6 detune=20 size=600 density=8 fx3Mix=0.55 mix=0.8 width=1.6" },
          { "Ambient", "Mist", "size=500 density=18 sprayPos=0.2 cutoff=3500 fx3Mix=0.5 fx3Tone=0.7 mix=0.7" },
        };
        count = (int) (sizeof (table) / sizeof (table[0]));
        return table;
    }

    inline const std::vector<Preset>& factory()
    {
        static const std::vector<Preset> list = []
        {
            std::vector<Preset> out;
            int n = 0;
            const Row* r = rows (n);
            for (int i = 0; i < n; ++i)
            {
                Preset p { r[i].category, r[i].name, {} };
                for (auto& tok : juce::StringArray::fromTokens (r[i].spec, " ", ""))
                    if (tok.contains ("="))
                        p.values.push_back ({ tok.upToFirstOccurrenceOf ("=", false, false),
                                              tok.fromFirstOccurrenceOf ("=", false, false).getFloatValue() });
                out.push_back (std::move (p));
            }
            return out;
        }();
        return list;
    }

    // Ganancia de salida calibrada por preset (dB; 0 = sin ajuste). Ver PresetLevels.h
    inline const float* levelsData() { return presetLevels; }

    inline void set (juce::AudioProcessorValueTreeState& s, const juce::String& id, float v)
    {
        if (auto* p = s.getParameter (id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (v));
            p->endChangeGesture();
        }
        else
            jassertfalse;
    }

    inline void loadFactory (juce::AudioProcessorValueTreeState& s, int index)
    {
        for (auto* p : s.processor.getParameters())
            p->setValueNotifyingHost (p->getDefaultValue());
        for (auto& v : factory()[(size_t) index].values)
            set (s, v.id, v.v);
        if (index < presetLevelCount && presetLevels[index] != 0.0f) set (s, "output", presetLevels[index]); // nivel calibrado
        s.state.setProperty ("presetName", factory()[(size_t) index].name, nullptr);
    }

    inline juce::File userFolder()
    {
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile (JucePlugin_Name).getChildFile ("Presets");
    }

    inline bool save (juce::AudioProcessorValueTreeState& s, const juce::File& file)
    {
        s.state.setProperty ("presetName", file.getFileNameWithoutExtension(), nullptr);
        auto xml = s.copyState().createXml();
        return xml != nullptr && file.getParentDirectory().createDirectory().wasOk() && xml->writeTo (file);
    }

    inline bool load (juce::AudioProcessorValueTreeState& s, const juce::File& file)
    {
        auto xml = juce::XmlDocument::parse (file);
        if (xml == nullptr || ! xml->hasTagName (s.state.getType())) return false;
        s.replaceState (juce::ValueTree::fromXml (*xml));
        s.state.setProperty ("presetName", file.getFileNameWithoutExtension(), nullptr);
        return true;
    }

    // Aleatorio dentro de rangos usables; no toca mix de salida ni ganancia
    inline void randomize (juce::AudioProcessorValueTreeState& s)
    {
        auto& r = juce::Random::getSystemRandom();
        auto in = [&] (const char* id, float a, float b) { set (s, id, a + (b - a) * r.nextFloat()); };
        in ("mode", 0, 2);        in ("position", 0.3f, 1);   in ("size", 30, 500);
        in ("density", 6, 45);    in ("sprayPos", 0, 0.2f);   in ("sprayPan", 0, 1);
        in ("reverse", 0, 0.6f);  in ("probability", 0.6f, 1); in ("octave", 0, 0.3f);
        in ("feedback", 0, 0.6f); in ("shape", 0.2f, 1);      in ("spatMode", 0, 4);
        in ("division", 1, 8);    in ("delayMix", 0, 0.35f);  in ("fx3Mix", 0, 0.5f);
        set (s, "coarse", (float) juce::Array<int> { -12, -5, 0, 0, 0, 7, 12 }[r.nextInt (7)]);
        s.state.setProperty ("presetName", "Random", nullptr);
    }
}
