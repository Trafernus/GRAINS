#include "Parameters.h"

const DestInfo& destInfo (int i)
{
   #define X(id, name, mn, mx, def, centre, unit, tip) { #id, name, (float) (mn), (float) (mx), (float) (def), (float) (centre), unit, tip },
    static const DestInfo table[] = { DESTS(X) };
   #undef X
    return table[i];
}

juce::String Params::modId (int dest, const char* suffix)
{
    return juce::String (destInfo (dest).id) + "_" + suffix;
}

juce::AudioProcessorValueTreeState::ParameterLayout Params::createLayout()
{
    using namespace juce;
    auto U = [] (const char* s) { return String::fromUTF8 (s); };
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto addFloat = [&] (const String& id, const String& name, NormalisableRange<float> range,
                         float def, const String& unit = {})
    {
        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID { id, 1 }, name, range, def,
            AudioParameterFloatAttributes().withStringFromValueFunction (
                [unit] (float v, int)
                {   // frecuencias largas en kHz: "20 kHz" cabe mejor en una perilla pequeña
                    if (unit == "Hz" && v >= 1000.0f) return String (v / 1000.0f, v < 10000.0f ? 1 : 0) + " kHz";
                    return String (v, std::abs (v) >= 100 ? 0 : 2) + " " + unit;
                })
                .withValueFromStringFunction ([] (const String& s) { return s.containsIgnoreCase ("k") ? s.getFloatValue() * 1000.0f : s.getFloatValue(); })));
    };
    auto addChoice = [&] (const String& id, const String& name, StringArray items, int def)
    {
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, def));
    };
    auto addBool = [&] (const String& id, const String& name, bool def)
    {
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def));
    };

    addChoice ("mode", "Mode", { U ("Clásico"), "Textura", U ("Rítmico") }, 0);
    addFloat ("bufferSec", "Buffer", { 1.0f, 16.0f, 0.1f }, 4.0f, "s");
    addBool ("freeze", "Freeze", false);
    addFloat ("layers", "Layers", { 1.0f, 8.0f, 1.0f }, 3.0f);
    addChoice ("division", "Division", { "1/4D", "1/4", "1/4T", "1/8D", "1/8", "1/8T",
                                         "1/16D", "1/16", "1/16T", "1/32D", "1/32", "1/32T" }, 4);
    addChoice ("trigger", "Trigger", { "Rejilla", "Golpes" }, 0);
    addFloat ("transSens", "Sensitivity", { 0.0f, 1.0f }, 0.5f);
    addBool ("quantize", "Quantize", false);
    addChoice ("scale", "Scale", { U ("Cromática"), "Mayor", "Menor", U ("Dórica"), "Frigia",
                                   U ("Menor armónica"), U ("Pentatónica mayor"), U ("Pentatónica menor") }, 0);
    addChoice ("root", "Root", { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0);
    addChoice ("spatMode", "Trajectory", { "Fijo", "Barrido I-D", "Circular", "Aleatorio", "Ping-pong" }, 0);

    addChoice ("filterType", "Filter Type", { "Pasa-bajos", "Pasa-altos", "Pasa-banda" }, 0);
    addBool ("filterOn", "Filter On", true);
    addBool ("delayOn", "Delay On", true);
    addBool ("delaySync", "Delay Sync", false);
    addChoice ("delayDiv", "Delay Div", { "1/4D", "1/4", "1/4T", "1/8D", "1/8", "1/8T",
                                          "1/16D", "1/16", "1/16T", "1/32D", "1/32", "1/32T" }, 3);
    addChoice ("fx3Type", "FX3 Type", { "Hall", "Drive", "Plate", "Room" }, 0);
    addBool ("delayPing", "Ping-Pong", false);
    addBool ("bypass", "Bypass", false);
    addBool ("fx3On", "FX3 On", true);

    addFloat ("envAttack", "Env Attack", { 1.0f, 500.0f, 0.0f, 0.4f }, 10.0f, "ms");
    addFloat ("envRelease", "Env Release", { 10.0f, 2000.0f, 0.0f, 0.4f }, 200.0f, "ms");
    addFloat ("envGain", "Env Gain", { 0.0f, 8.0f }, 2.0f, "x");

    for (int m = 0; m < numMacros; ++m)
        addFloat ("macro" + String (m + 1), "Macro " + String (m + 1), { 0.0f, 1.0f }, 0.0f);

    // Mapeos de fábrica: M1 caos, M2 nube, M3 espacio, M4 oscurecer
    auto factory = [] (int dest, int macro) -> float
    {
        if (macro == 0 && dest == Dest::sprayPos)   return 0.6f;
        if (macro == 0 && dest == Dest::sprayPitch) return 0.25f;
        if (macro == 1 && dest == Dest::size)       return 0.4f;
        if (macro == 1 && dest == Dest::density)    return 0.3f;
        if (macro == 2 && dest == Dest::delayMix)   return 0.4f;
        if (macro == 2 && dest == Dest::fx3Mix)     return 0.6f;
        if (macro == 3 && dest == Dest::cutoff)     return -0.6f;
        return 0.0f;
    };

    for (int d = 0; d < Dest::count; ++d)
    {
        const auto& i = destInfo (d);
        NormalisableRange<float> range (i.min, i.max);
        if (i.centre > 0.0f) range.setSkewForCentre (i.centre);
        addFloat (i.id, i.name, range, i.def, i.unit);

        const String n (i.name);
        for (int m = 0; m < numMacros; ++m)
            addFloat (modId (d, ("m" + String (m + 1)).toRawUTF8()), n + " < M" + String (m + 1),
                      { -1.0f, 1.0f }, factory (d, m));
        addFloat (modId (d, "env"), n + " < Env", { -1.0f, 1.0f }, 0.0f);
        addFloat (modId (d, "lfoDepth"), n + " LFO Depth", { 0.0f, 1.0f }, 0.0f);
        addFloat (modId (d, "lfoRate"), n + " LFO Rate", { 0.01f, 20.0f, 0.0f, 0.35f }, 1.0f, "Hz");
        addChoice (modId (d, "lfoShape"), n + " LFO Shape", { "Seno", U ("Triángulo"), "Diente", "Cuadrada", "S&H" }, 0);
    }
    return layout;
}
