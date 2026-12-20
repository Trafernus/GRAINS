#include <cstdio>
#include <cstdlib>
#include <atomic>
#include "../Source/PluginProcessor.h"
#include "../Source/Presets.h"

// En Linux/glibc contamos cada malloc hecho dentro de processBlock
#if defined(__GLIBC__)
static thread_local bool counting = false; // solo el hilo de audio
static std::atomic<int> allocations { 0 };
extern "C" void* __libc_malloc (size_t);
extern "C" void* __libc_calloc (size_t, size_t);
extern "C" void* __libc_realloc (void*, size_t);
extern "C" void* malloc (size_t n)            { if (counting) ++allocations; return __libc_malloc (n); }
extern "C" void* calloc (size_t a, size_t b)  { if (counting) ++allocations; return __libc_calloc (a, b); }
extern "C" void* realloc (void* p, size_t n)  { if (counting) ++allocations; return __libc_realloc (p, n); }
#else
static thread_local bool counting = false; // solo el hilo de audio
static std::atomic<int> allocations { 0 };
#endif

static int failures = 0;
static void check (bool ok, const char* what) { std::printf ("%s  %s\n", ok ? "PASS" : "FAIL", what); failures += ok ? 0 : 1; }

struct FakeHead : juce::AudioPlayHead
{
    double ppq = 0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo i; i.setBpm (120.0); i.setPpqPosition (ppq); i.setIsPlaying (true); return i;
    }
};

static void set (GranularProcessor& p, const char* id, float v)
{
    auto* q = p.state.getParameter (id);
    q->setValueNotifyingHost (q->convertTo0to1 (v));
}

// Devuelve RMS del último segundo; marca NaN/inf como -1
static double run (GranularProcessor& p, double sr, int block, double seconds, bool signal, FakeHead* head = nullptr)
{
    juce::AudioBuffer<float> b (2, block);
    juce::MidiBuffer midi;
    static double phase = 0;
    double sum = 0; int count = 0;
    const int blocks = (int) (seconds * sr / block);
    for (int k = 0; k < blocks; ++k)
    {
        for (int i = 0; i < block; ++i, phase += 220.0 / sr)
            for (int c = 0; c < 2; ++c)
                b.setSample (c, i, signal ? 0.5f * (float) std::sin (phase * juce::MathConstants<double>::twoPi) : 0.0f);
        counting = true;
        p.processBlock (b, midi);
        counting = false;
        if (head != nullptr) head->ppq += block * 2.0 / sr;
        for (int i = 0; i < block; ++i)
        {
            const float v = b.getSample (0, i);
            if (! std::isfinite (v) || std::abs (v) > 8.0f) return -1;
            if (k >= blocks - (int) (sr / block)) { sum += (double) v * v; ++count; }
        }
    }
    return std::sqrt (sum / juce::jmax (1, count));
}

int main (int argc, char**)
{
    juce::ScopedJuceInitialiser_GUI init;

    check (Quantizer::quantize (1.0f, 1, 0) == 0.0f || Quantizer::quantize (1.0f, 1, 0) == 2.0f, "Major: 1 st se ajusta a 0 o 2");
    check (Quantizer::quantize (3.6f, 2, 0) == 3.0f, "Minor: 3.6 -> 3");
    check (Quantizer::quantize (1.0f, 6, 1) == 1.0f, "Root C#: la tónica se respeta");
    check (Quantizer::quantize (6.4f, 0, 0) == 6.0f, "Chromatic: redondea");

    const char* names[] = { "Classic", "Texture", "Rhythmic" };
    for (double sr : { 44100.0, 96000.0 })
        for (int block : { 64, 512 })
            for (int m = 0; m < 3; ++m)
            {
                GranularProcessor p;
                p.prepareToPlay (sr, block);
                set (p, "mode", (float) m); set (p, "mix", 1.0f);
                for (int i = 1; i <= 4; ++i) set (p, ("macro" + juce::String (i)).toRawUTF8(), 0.7f);
                const double rms = run (p, sr, block, 3.0, true);
                std::printf ("      %s %.0f/%d rms=%.3f\n", names[m], sr, block, rms);
                check (rms > 0.005, "modo produce audio finito");
            }

    for (bool on : { false, true })
    {
        GranularProcessor p; p.prepareToPlay (48000, 256);
        set (p, "quantize", on ? 1.0f : 0.0f); set (p, "scale", 2); set (p, "coarse", 5); set (p, "sprayPitch", 7);
        check (run (p, 48000, 256, 2.0, true) > 0.005, on ? "quantize on" : "quantize off");
    }

    {
        GranularProcessor p; p.prepareToPlay (48000, 256);
        set (p, "mix", 1.0f);
        run (p, 48000, 256, 4.5, true);
        set (p, "freeze", 1.0f);
        check (run (p, 48000, 256, 8.0, false) > 0.01, "freeze sigue sonando con entrada en silencio");
        set (p, "freeze", 0.0f);
        check (run (p, 48000, 256, 8.0, false) < 0.001, "sin freeze el silencio vacia la nube");
    }

    {
        GranularProcessor p; FakeHead head;
        p.setPlayHead (&head); p.prepareToPlay (48000, 512);
        set (p, "mode", 2); set (p, "division", 7); // 1/16 a 120 BPM = 8 por segundo
        run (p, 48000, 480, 4.0, true, &head);
        const int n = p.engine.spawnCount();
        std::printf ("      disparos 1/16 en 4 s: %d\n", n);
        check (std::abs (n - 32) <= 1, "tempo sync");
    }

    {
        GranularProcessor p; p.prepareToPlay (48000, 480);
        set (p, "mode", 2); set (p, "trigger", 1);
        juce::AudioBuffer<float> b (2, 480); juce::MidiBuffer midi;
        for (int k = 0; k < 400; ++k) // 4 s, un golpe cada 0.5 s
        {
            b.clear();
            if (k % 50 == 10)
                for (int i = 0; i < 480; ++i)
                    for (int c = 0; c < 2; ++c) b.setSample (c, i, 0.8f * std::sin (i * 0.05f));
            p.processBlock (b, midi);
        }
        std::printf ("      transitorios detectados: %d de 8\n", p.engine.spawnCount());
        check (p.engine.spawnCount() == 8, "disparo por transitorios");
    }

    {
        GranularProcessor p; p.prepareToPlay (48000, 512);
        set (p, "mode", 1); set (p, "layers", 8); set (p, "density", 100); set (p, "size", 1000);
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        check (run (p, 48000, 512, 10.0, true) >= 0, "peor caso estable (128 granos)");
        std::printf ("      CPU peor caso: %.1f%% de un nucleo\n", (juce::Time::getMillisecondCounterHiRes() - t0) / 100.0);

        juce::MemoryBlock state; p.getStateInformation (state);
        GranularProcessor q; q.setStateInformation (state.getData(), (int) state.getSize());
        check (q.state.getRawParameterValue ("layers")->load() == 8.0f, "guardar/restaurar estado");
    }

    {
        int bad = 0;
        for (int i = 0; i < (int) Presets::factory().size(); ++i)
        {
            GranularProcessor p; FakeHead head; p.setPlayHead (&head); p.prepareToPlay (48000, 480);
            Presets::loadFactory (p.state, i);
            for (auto& v : Presets::factory()[(size_t) i].values)
                if (p.state.getParameter (v.id) == nullptr) ++bad;
            const double rms = run (p, 48000, 480, 5.0, true, &head);
            if (rms < 0.003) { std::printf ("      preset %s rms=%f\n", Presets::factory()[(size_t) i].name, rms); ++bad; }
        }
        check (bad == 0, "todos los presets de fabrica suenan");

        GranularProcessor p; p.prepareToPlay (48000, 512);
        set (p, "feedback", 0.95f); set (p, "reverse", 1); set (p, "octave", 1); set (p, "density", 100); set (p, "mix", 1);
        check (run (p, 48000, 512, 20.0, true) >= 0, "reverse + octava + feedback estable");
        set (p, "freeze", 1);
        check (run (p, 48000, 512, 5.0, false) > 0.003, "reverse dentro de freeze");

        auto file = juce::File::createTempFile (".xml");
        set (p, "reverse", 0.5f); Presets::save (p.state, file);
        GranularProcessor q;
        check (Presets::load (q.state, file) && std::abs (q.state.getRawParameterValue ("reverse")->load() - 0.5f) < 0.001f,
               "guardar y cargar preset de usuario");
        file.deleteFile();
    }

    {
        GranularProcessor p; p.prepareToPlay (48000, 480);
        set (p, "scan", 1.0f); set (p, "mix", 1.0f);
        run (p, 48000, 480, 0.1, true);
        const float p0 = p.engine.effectivePosition();
        run (p, 48000, 480, 1.0, true);
        const float p1 = p.engine.effectivePosition();
        std::printf ("      auto-escaneo: %.3f -> %.3f\n", p0, p1);
        check (std::abs (p1 - p0) > 0.05f, "auto-escaneo mueve el punto de lectura");

        set (p, "scan", 0.0f); set (p, "density", 50);
        run (p, 48000, 480, 0.5, true);
        int active = 0;
        for (int i = 0; i < GranularEngine::maxGrains; ++i) active += p.engine.grainInfo (i).active ? 1 : 0;
        check (active > 0, "la UI recibe datos de granos activos");
    }

    std::printf ("      mallocs en processBlock: %d\n", allocations.load());
    check (allocations == 0, "sin asignaciones en el hilo de audio");

    if (argc > 1) // vuelca la tabla de parámetros
    {
        GranularProcessor p;
        for (auto* x : p.getParameters())
            if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (x))
                std::printf ("P|%s|%g|%g|%g\n", r->paramID.toRawUTF8(), r->getNormalisableRange().start,
                             r->getNormalisableRange().end, r->convertFrom0to1 (r->getDefaultValue()));
    }
    return failures;
}
