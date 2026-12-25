# Haunted Grains (VST3 / AU / Standalone)

## Novedades v0.4
- Interfaz de una sola pantalla: visor de granos grande, macros y salida a la derecha, módulos de sonido y efectos debajo. La pestaña Modulación queda aparte.
- Sonido más profesional: reverb nueva de 8 líneas (Hall, Plate, Room), delay con ping-pong y repeticiones filtradas, drive sin aliasing, supermuestreo en granos que suben de tono, bloqueo de continua y limitador suave de salida.
- Mezcla de potencia constante, anchura estéreo y bypass.
- 69 presets en 9 categorías (Pads, Texturas, Voces, Ritmo, Urban, Bajo, FX, Lo-Fi, Ambient), con el volumen calibrado para que todos suenen parejo.
- Selector de presets por categorías y botón A/B para comparar.

## Novedades v0.3
- Interfaz nueva en español con tres pestañas: Tocar, Sonido y Modulación.
- La pantalla muestra cómo nacen los granos: ancho = tamaño, altura = tono, color = paneo, banda = dispersión. Se edita con el mouse (clic: posición, Shift+arrastrar: región de freeze).
- Ayuda "¿Cómo funciona?" en el botón `?` (se abre sola la primera vez).
- Los controles cambian según el modo (Textura muestra capas; Rítmico muestra división y disparo).
- Auto Scan: mueve solo el punto de lectura por el buffer o por la región congelada.
- Las perillas muestran el valor modulado en tiempo real.
- Preset "Pad - Slow Scan".

## Novedades v0.2
- 16 presets de fábrica, presets de usuario (Save) y botón Random.
- Reverse, Probability, Octave Up y Grain Feedback (modulables en la matriz).
- Delay sincronizado al tempo: `delaySync` (def. off) y `delayDiv` (def. 1/8D).

## Arquitectura
```
in -> Modulation (bloques de 32 muestras: macros + envolvente + LFO)
   -> GranularEngine: buffer circular -> scheduler -> 128 GrainVoice (+ Quantizer, Spatializer)
   -> EffectsChain: filtro -> delay -> reverb/drive
   -> dry/wet -> output
```
| Archivo | Contenido |
|---|---|
| GranularEngine | buffer, scheduler, freeze, transitorios, tempo |
| GrainVoice | lectura Hermite, ventana Tukey, bucle con crossfade |
| Quantizer / Spatializer | escalas / trayectorias |
| Modulation | suavizado, macros, envolvente, LFO |
| Effects | las tres ranuras |
| Parameters | definición de parámetros (APVTS) |
| PluginProcessor / PluginEditor | host e interfaz |

## Parámetros
| ID | Rango | Default |
|---|---|---|
| `mode` | Classic, Texture, Rhythmic | Classic |
| `bufferSec` | 1 … 16 | 4 |
| `freeze` | off / on | off |
| `layers` | 1 … 8 | 3 |
| `division` | 1/4D … 1/32T (def. 1/8) | 1/8 |
| `trigger` | Grid, Transient | Grid |
| `transSens` | 0 … 1 | 0.5 |
| `quantize` | off / on | off |
| `scale` | Chromatic, Major, Minor, Dorian, Phrygian, Harmonic Min, Maj/Min Pent | Chromatic |
| `root` | C … B | C … B |
| `spatMode` | Static, Sweep L-R, Circular, Random, Ping-Pong | Static |
| `filterType` | LP, HP, BP | LP |
| `filterOn` | off / on | on |
| `delayOn` | off / on | on |
| `fx3Type` | Reverb, Drive | Reverb |
| `fx3On` | off / on | on |
| `envAttack` | 1 … 500 | 10 |
| `envRelease` | 10 … 2000 | 200 |
| `envGain` | 0 … 8 | 2 |
| `macro1` | 0 … 1 | 0 |
| `macro2` | 0 … 1 | 0 |
| `macro3` | 0 … 1 | 0 |
| `macro4` | 0 … 1 | 0 |
| `position` | 0 … 1 | 0.85 |
| `size` | 10 … 1000 | 120 |
| `density` | 0.5 … 100 | 20 |
| `coarse` | -24 … 24 | 0 |
| `fine` | -100 … 100 | 0 |
| `sprayPos` | 0 … 0.5 | 0.02 |
| `sprayPitch` | 0 … 12 | 0 |
| `sprayPan` | 0 … 1 | 0.2 |
| `pan` | -1 … 1 | 0 |
| `grainGain` | 0 … 2 | 1 |
| `shape` | 0.02 … 1 | 1 |
| `detune` | 0 … 50 | 12 |
| `layerOffset` | 0 … 250 | 30 |
| `spatRate` | 0.01 … 10 | 0.5 |
| `spatDepth` | 0 … 1 | 0.5 |
| `freezeStart` | 0 … 1 | 0.5 |
| `freezeEnd` | 0 … 1 | 1 |
| `cutoff` | 20 … 20000 | 20000 |
| `reso` | 0.3 … 8 | 0.707 |
| `filterMix` | 0 … 1 | 1 |
| `delayTime` | 1 … 2000 | 350 |
| `delayFb` | 0 … 0.95 | 0.4 |
| `delayMix` | 0 … 1 | 0 |
| `fx3Amount` | 0 … 1 | 0.6 |
| `fx3Tone` | 0 … 1 | 0.5 |
| `fx3Mix` | 0 … 1 | 0 |
| `mix` | 0 … 1 | 0.5 |
| `output` | -24 … 12 | 0 |

### Modulación
Cada parámetro continuo, desde `position` hasta `output` (34), tiene además:

| Sufijo | Rango | Default |
|---|---|---|
| `_m1` … `_m4` | -1 … 1 | 0 (salvo mapeos de fábrica) |
| `_env` | -1 … 1 | 0 |
| `_lfoDepth` | 0 … 1 | 0 |
| `_lfoRate` | 0.01 … 20 Hz | 1 |
| `_lfoShape` | Sine, Triangle, Saw, Square, S&H | Sine |

Mapeos de fábrica: M1 spray (caos), M2 size/density, M3 delay/reverb, M4 baja el cutoff.
Los selectores, interruptores, `bufferSec`, `layers` y los controles del seguidor no son modulables.

## Compilar
Necesitas CMake 3.22+ y Git. JUCE 9.0.7 se descarga solo.

**Windows** (Visual Studio 2022 o posterior, con "Desarrollo para escritorio con C++"):
```
cmake -B build
cmake --build build --config Release
```
Copia la carpeta `build\GranularFX_artefacts\Release\VST3\Haunted Grains.vst3`
a `C:\Program Files\Common Files\VST3\` (pide permisos de administrador).

**macOS** (Xcode):
```
cmake -B build -G Xcode -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release
cp -R "build/GranularFX_artefacts/Release/VST3/Haunted Grains.vst3" ~/Library/Audio/Plug-Ins/VST3/
cp -R "build/GranularFX_artefacts/Release/AU/Haunted Grains.component" ~/Library/Audio/Plug-Ins/Components/
auval -v aufx Hgrn Hhmu
```
Para distribuirlo a otras Macs hay que firmarlo y notarizarlo.
Luego reescanea plugins en tu DAW.

**Licencia:** JUCE es AGPLv3 o comercial. Revisa los términos antes de vender el plugin.

## Plan de pruebas
Automáticas: añade `-DBUILD_TESTS=ON`, compila el target `EngineTests` y ejecútalo.

Manuales en el DAW:
1. **Classic:** loop vocal, Dry/Wet 100%. Mueve Position, Size y Density. No debe haber clics.
2. **Texture:** Layers 1 → 8 y Detune 25 ct. Debe sonar más ancho sin saltos grandes de volumen.
3. **Rhythmic:** loop de batería a 90 BPM. Prueba 1/8, 1/16T y 1/8D; salta en la línea de tiempo y haz loop. Con Trigger = Transient debe disparar con cada golpe.
4. **Cuantización:** nota sostenida en C, Spray Pitch 7. Compara Quantize off y on (Minor, C).
5. **Freeze:** actívalo, detén la entrada, arrastra regiones en la waveform y desactívalo.
6. **Tempo sync:** cambia el BPM en reproducción y comprueba que los granos sigan la rejilla.
7. **Estado:** guarda, cierra y reabre el proyecto; prueba automatización de macros.
8. **Rendimiento:** 44.1 y 96 kHz, buffers de 64 y 512.

## Límites
- Cambiar el sample rate vacía el buffer.
- El audio del buffer y del freeze no se guarda con el proyecto.
