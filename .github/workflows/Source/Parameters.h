#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// Destinos modulables (parámetros continuos). El orden define el índice.
#define DESTS(X) \
 X(position,     "Position",       0,    1,     0.85f, 0,    "",   "Punto de lectura (0 = audio más antiguo, 1 = más reciente)") \
 X(size,         "Size",           10,   1000,  120,   150,  "ms", "Duración de cada grano") \
 X(density,      "Density",        0.5f, 100,   20,    12,   "Hz", "Granos por segundo (modos Classic y Texture)") \
 X(coarse,       "Pitch",          -24,  24,    0,     0,    "st", "Transposición en semitonos") \
 X(fine,         "Fine",           -100, 100,   0,     0,    "ct", "Ajuste fino en cents") \
 X(sprayPos,     "Spray Pos",      0,    0.5f,  0.02f, 0,    "",   "Aleatoriedad de posición") \
 X(sprayPitch,   "Spray Pitch",    0,    12,    0,     0,    "st", "Aleatoriedad de tono") \
 X(sprayPan,     "Spray Pan",      0,    1,     0.2f,  0,    "",   "Aleatoriedad de paneo") \
 X(pan,          "Pan",            -1,   1,     0,     0,    "",   "Paneo base de los granos") \
 X(grainGain,    "Grain Amp",      0,    2,     1,     0,    "x",  "Amplitud de los granos") \
 X(shape,        "Window",         0.02f,1,     1,     0,    "",   "Ventana Tukey (bajo = bordes duros, 1 = Hann)") \
 X(detune,       "Detune",         0,    50,    12,    0,    "ct", "Desafinación entre capas (Texture)") \
 X(layerOffset,  "Layer Offset",   0,    250,   30,    0,    "ms", "Desfase entre capas (Texture)") \
 X(spatRate,     "Spat Rate",      0.01f,10,    0.5f,  1,    "Hz", "Velocidad de la trayectoria") \
 X(spatDepth,    "Spat Depth",     0,    1,     0.5f,  0,    "",   "Amplitud de la trayectoria") \
 X(freezeStart,  "Freeze Start",   0,    1,     0.5f,  0,    "",   "Inicio de la región congelada") \
 X(freezeEnd,    "Freeze End",     0,    1,     1,     0,    "",   "Fin de la región congelada") \
 X(cutoff,       "Cutoff",         20,   20000, 20000, 1000, "Hz", "Frecuencia del filtro") \
 X(reso,         "Resonance",      0.3f, 8,     0.707f,1.5f, "",   "Resonancia del filtro") \
 X(filterMix,    "Filter Mix",     0,    1,     1,     0,    "",   "Mezcla del filtro") \
 X(delayTime,    "Delay Time",     1,    2000,  350,   300,  "ms", "Tiempo de delay") \
 X(delayFb,      "Feedback",       0,    0.95f, 0.4f,  0,    "",   "Realimentación del delay") \
 X(delayMix,     "Delay Mix",      0,    1,     0,     0,    "",   "Mezcla del delay") \
 X(fx3Amount,    "Size / Drive",   0,    1,     0.6f,  0,    "",   "Tamaño de reverb o cantidad de drive") \
 X(fx3Tone,      "Damp / Tone",    0,    1,     0.5f,  0,    "",   "Amortiguación de reverb o brillo del drive") \
 X(fx3Mix,       "FX3 Mix",        0,    1,     0,     0,    "",   "Mezcla de reverb/drive") \
 X(mix,          "Dry/Wet",        0,    1,     0.5f,  0,    "",   "Mezcla entre señal original y procesada") \
 X(output,       "Output",         -24,  12,    0,     0,    "dB", "Ganancia de salida") \
 X(reverse,      "Reverse",        0,    1,     0,     0,    "",   "Probabilidad de que un grano suene al revés") \
 X(probability,  "Probability",    0,    1,     1,     0,    "",   "Probabilidad de que cada disparo suene") \
 X(octave,       "Octave Up",      0,    1,     0,     0,    "",   "Probabilidad de subir un grano una octava") \
 X(feedback,     "Grain Feedback", 0,    0.95f, 0,     0,    "",   "Reinyecta la nube al buffer")

namespace Dest
{
   #define X(id, ...) id,
    enum ID { DESTS(X) count };
   #undef X
}

struct DestInfo { const char* id; const char* name; float min, max, def, centre; const char* unit; const char* tip; };
const DestInfo& destInfo (int index);

namespace Params
{
    constexpr int numMacros = 4;
    juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::String modId (int dest, const char* suffix); // p. ej. "size_m1"
}
