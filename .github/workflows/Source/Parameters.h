#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// Destinos modulables (parámetros continuos). El orden define el índice.
#define DESTS(X) \
 X(position,     "Position",       0,    1,     0.85f, 0,    "",   "Posición: de dónde se cortan los granos dentro del audio grabado. Izquierda = pasado lejano, derecha = ahora mismo.") \
 X(size,         "Size",           10,   1000,  120,   150,  "ms", "Tamaño: duración de cada grano. Corto = granular y áspero; largo = reconocible y suave.") \
 X(density,      "Density",        0.5f, 100,   20,    12,   "Hz", "Densidad: cuántos granos nacen por segundo. Más = sonido continuo; menos = granos sueltos.") \
 X(coarse,       "Pitch",          -24,  24,    0,     0,    "st", "Tono: sube o baja los granos en semitonos (12 = una octava).") \
 X(fine,         "Fine",           -100, 100,   0,     0,    "ct", "Ajuste fino del tono en cents (100 cents = 1 semitono).") \
 X(sprayPos,     "Spray Pos",      0,    0.5f,  0.02f, 0,    "",   "Dispersión: cuánto se aleja cada grano del punto de lectura. Es la banda violeta de la pantalla.") \
 X(sprayPitch,   "Spray Pitch",    0,    12,    0,     0,    "st", "Dispersión de tono: cada grano cambia de tono al azar hasta este número de semitonos.") \
 X(sprayPan,     "Spray Pan",      0,    1,     0.2f,  0,    "",   "Dispersión estéreo: cada grano cae en un lugar al azar entre izquierda y derecha.") \
 X(pan,          "Pan",            -1,   1,     0,     0,    "",   "Centro del paneo de los granos.") \
 X(grainGain,    "Grain Amp",      0,    2,     1,     0,    "x",  "Volumen de los granos antes de los efectos.") \
 X(shape,        "Window",         0.02f,1,     1,     0,    "",   "Suavidad: 1 = cada grano entra y sale suave; bajo = bordes duros, sonido más digital.") \
 X(detune,       "Detune",         0,    50,    12,    0,    "ct", "Desafinación entre capas (modo Textura). Más = coro más ancho.") \
 X(layerOffset,  "Layer Offset",   0,    250,   30,    0,    "ms", "Desfase en el tiempo entre capas (modo Textura).") \
 X(spatRate,     "Spat Rate",      0.01f,10,    0.5f,  1,    "Hz", "Velocidad del movimiento estéreo de los granos.") \
 X(spatDepth,    "Spat Depth",     0,    1,     0.5f,  0,    "",   "Amplitud del movimiento estéreo: 0 = quieto en el centro, 1 = de lado a lado.") \
 X(freezeStart,  "Freeze Start",   0,    1,     0.5f,  0,    "",   "Inicio de la región que se repite al congelar (0 = pasado, 1 = ahora).") \
 X(freezeEnd,    "Freeze End",     0,    1,     1,     0,    "",   "Fin de la región que se repite al congelar.") \
 X(cutoff,       "Cutoff",         20,   20000, 20000, 1000, "Hz", "Frecuencia de corte del filtro.") \
 X(reso,         "Resonance",      0.3f, 8,     0.707f,1.5f, "",   "Resonancia: realza la zona del corte.") \
 X(filterMix,    "Filter Mix",     0,    1,     1,     0,    "",   "Cuánto filtro se mezcla.") \
 X(delayTime,    "Delay Time",     1,    2000,  350,   300,  "ms", "Tiempo entre repeticiones (se ignora con Sync activado).") \
 X(delayFb,      "Feedback",       0,    0.95f, 0.4f,  0,    "",   "Repeticiones del delay.") \
 X(delayMix,     "Delay Mix",      0,    1,     0,     0,    "",   "Cuánto delay se mezcla.") \
 X(fx3Amount,    "Size / Drive",   0,    1,     0.6f,  0,    "",   "Tamaño de la reverb o cantidad de saturación.") \
 X(fx3Tone,      "Damp / Tone",    0,    1,     0.5f,  0,    "",   "Reverb: amortiguación de agudos. Drive: brillo.") \
 X(fx3Mix,       "FX3 Mix",        0,    1,     0,     0,    "",   "Cuánta reverb o drive se mezcla.") \
 X(mix,          "Dry/Wet",        0,    1,     0.5f,  0,    "",   "Mezcla: 0 = solo tu audio original, 1 = solo los granos y efectos.") \
 X(output,       "Output",         -24,  12,    0,     0,    "dB", "Volumen de salida.") \
 X(reverse,      "Reverse",        0,    1,     0,     0,    "",   "Reversa: probabilidad de que un grano suene al revés.") \
 X(probability,  "Probability",    0,    1,     1,     0,    "",   "Probabilidad: con 0.5 la mitad de los granos se saltan, para un sonido más espaciado.") \
 X(octave,       "Octave Up",      0,    1,     0,     0,    "",   "Octava arriba: probabilidad de que un grano suba 12 semitonos (efecto shimmer).") \
 X(feedback,     "Grain Feedback", 0,    0.95f, 0,     0,    "",   "Realimentación: los granos vuelven a grabarse y generan más granos. Cuidado: alto = se acumula.") \
 X(scan,         "Auto Scan",      -1,   1,     0,     0,    "",   "Auto-escaneo: mueve solo el punto de lectura por el audio. 0 = quieto; negativo = hacia atrás.") \
 X(width,        "Stereo Width",   0,    2,     1,     0,    "x",  "Anchura estéreo de la salida: 0 = mono, 1 = normal, 2 = muy ancho.")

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
