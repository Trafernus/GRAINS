#pragma once
#include "Parameters.h"

// Presets de fábrica (valores reales) y presets del usuario en archivos XML.
namespace Presets
{
    struct Value { const char* id; float v; };
    struct Preset { const char* name; std::vector<Value> values; };

    // mode: 0 Classic, 1 Texture, 2 Rhythmic. division: 1=1/4, 3=1/8D, 4=1/8, 7=1/16, 8=1/16T
    inline const std::vector<Preset>& factory()
    {
        static const std::vector<Preset> list = {
          { "Init", {} },
          { "Pad - Soft Cloud",     { {"mode",1},{"size",450},{"density",12},{"sprayPos",0.08f},{"fx3Mix",0.45f},{"fx3Amount",0.85f},{"mix",0.65f} } },
          { "Pad - Frozen Choir",   { {"mode",1},{"layers",6},{"detune",18},{"size",700},{"density",8},{"spatMode",2},{"spatRate",0.15f},{"fx3Mix",0.5f},{"mix",0.8f} } },
          { "Pad - Octave Shimmer", { {"mode",1},{"octave",0.4f},{"size",350},{"feedback",0.45f},{"fx3Mix",0.55f},{"fx3Amount",0.9f},{"mix",0.6f} } },
          { "Vox - Ghost Double",   { {"size",90},{"density",35},{"fine",8},{"position",0.98f},{"sprayPan",0.8f},{"mix",0.35f} } },
          { "Vox - Reverse Tail",   { {"reverse",1},{"size",500},{"density",6},{"fx3Mix",0.4f},{"mix",0.45f} } },
          { "Vox - Minor Harmony",  { {"quantize",1},{"scale",2},{"coarse",3},{"size",160},{"density",25},{"mix",0.4f} } },
          { "Rhythm - 1/16 Chop",   { {"mode",2},{"division",7},{"size",90},{"sprayPos",0.2f},{"shape",0.3f},{"mix",0.7f} } },
          { "Rhythm - Triplet Bounce", { {"mode",2},{"division",8},{"size",110},{"spatMode",4},{"spatDepth",0.8f},{"delayMix",0.25f},{"delaySync",1},{"delayDiv",3} } },
          { "Rhythm - Transient Stutter", { {"mode",2},{"trigger",1},{"size",180},{"reverse",0.3f},{"mix",0.7f} } },
          { "Rhythm - Half Chance", { {"mode",2},{"division",4},{"probability",0.5f},{"size",220},{"octave",0.25f},{"delayMix",0.3f},{"delaySync",1},{"delayDiv",4} } },
          { "FX - Infinite Feedback", { {"size",300},{"density",14},{"feedback",0.85f},{"sprayPos",0.15f},{"delayMix",0.2f},{"mix",0.6f} } },
          { "FX - Octave Down",     { {"coarse",-12},{"size",200},{"density",25},{"cutoff",2500},{"mix",0.5f} } },
          { "FX - Broken Tape",     { {"coarse",-2},{"reverse",0.25f},{"probability",0.7f},{"sprayPitch",0.6f},{"size",140},{"fx3Type",1},{"fx3Mix",0.5f},{"fx3Amount",0.3f} } },
          { "FX - Wide Orbit",      { {"spatMode",2},{"spatRate",0.6f},{"spatDepth",1},{"size",150},{"density",30},{"mix",0.6f} } },
          { "Lo-Fi - Dark Grain",   { {"size",35},{"density",45},{"shape",0.15f},{"cutoff",1800},{"reso",1.4f},{"fx3Type",1},{"fx3Mix",0.6f} } }
        };
        return list;
    }

    inline void set (juce::AudioProcessorValueTreeState& s, const char* id, float v)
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
