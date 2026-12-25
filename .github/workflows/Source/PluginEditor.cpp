#include "PluginEditor.h"
#include "Presets.h"

namespace
{
    using namespace Theme;
    juce::String utf8 (const char* s) { return juce::String::fromUTF8 (s); }

    const std::map<juce::String, const char*>& labels()
    {
        static const std::map<juce::String, const char*> m = {
            { "position", "Posición" }, { "size", "Tamaño" }, { "density", "Densidad" }, { "coarse", "Tono" },
            { "fine", "Ajuste fino" }, { "sprayPos", "Dispersión" }, { "sprayPitch", "Disp. tono" },
            { "sprayPan", "Disp. estéreo" }, { "pan", "Pan base" }, { "grainGain", "Vol. granos" },
            { "shape", "Suavidad" }, { "detune", "Desafinación" }, { "layerOffset", "Desfase" },
            { "spatRate", "Velocidad" }, { "spatDepth", "Amplitud" }, { "freezeStart", "Región: inicio" },
            { "freezeEnd", "Región: fin" }, { "cutoff", "Corte" }, { "reso", "Resonancia" },
            { "filterMix", "Mezcla" }, { "delayTime", "Tiempo" }, { "delayFb", "Repeticiones" },
            { "delayMix", "Mezcla" }, { "fx3Amount", "Cantidad" }, { "fx3Tone", "Tono" }, { "fx3Mix", "Mezcla" },
            { "mix", "Dry/Wet" }, { "output", "Salida" }, { "reverse", "Reversa" }, { "probability", "Probabilidad" },
            { "octave", "Octava +" }, { "feedback", "Realimentac." }, { "scan", "Auto-escaneo" },
            { "mode", "Modo" }, { "bufferSec", "Memoria" }, { "freeze", "Congelar" }, { "layers", "Capas" },
            { "division", "División" }, { "trigger", "Disparo" }, { "transSens", "Sensibilidad" },
            { "quantize", "Cuantizar" }, { "scale", "Escala" }, { "root", "Nota base" },
            { "spatMode", "Movimiento" }, { "filterType", "Tipo" }, { "delaySync", "Sync" },
            { "delayDiv", "División" }, { "fx3Type", "Tipo" }, { "envAttack", "Ataque" },
            { "envRelease", "Caída" }, { "envGain", "Ganancia" },
            { "width", "Anchura" }, { "delayPing", "Ping-pong" }, { "bypass", "Bypass" },
            { "macro1", "M1 Caos" }, { "macro2", "M2 Nube" }, { "macro3", "M3 Espacio" }, { "macro4", "M4 Oscuro" } };
        return m;
    }

    juce::String labelFor (const juce::String& id)
    {
        auto it = labels().find (id);
        return it != labels().end() ? utf8 (it->second) : id;
    }

    juce::String tipFor (const juce::String& id)
    {
        for (int d = 0; d < Dest::count; ++d)
            if (id == destInfo (d).id) return utf8 (destInfo (d).tip);

        static const std::map<juce::String, const char*> tips = {
            { "mode", "Clásico: granos sueltos. Textura: granos densos en capas. Rítmico: granos al tempo." },
            { "bufferSec", "Memoria: cuántos segundos de audio reciente puede usar el plugin." },
            { "freeze", "Congelar: deja de grabar y repite la región marcada en la pantalla." },
            { "layers", "Capas: cuántas voces se apilan en cada disparo." },
            { "division", "División del tempo: 1/4 es una negra, 1/16 una semicorchea, T = tresillo, D = con puntillo." },
            { "trigger", "Rejilla: dispara con el tempo del host. Golpes: dispara cuando detecta un ataque." },
            { "transSens", "Qué tan fácil detecta golpes. Más alto = más disparos." },
            { "quantize", "Ajusta el tono de cada grano a las notas de la escala." },
            { "scale", "Escala a la que se ajustan los tonos." },
            { "root", "Nota base de la escala. Se asume que tu audio está en esta nota." },
            { "spatMode", "Cómo se mueven los granos entre izquierda y derecha." },
            { "delaySync", "El delay sigue el tempo del proyecto." },
            { "delayDiv", "División del tempo para el delay." },
            { "envAttack", "Qué tan rápido reacciona la envolvente a tu audio." },
            { "envRelease", "Qué tan lento cae la envolvente." },
            { "envGain", "Sensibilidad de la envolvente de entrada." },
            { "fx3Type", "Hall y Plate: reverbs de sala y de placa. Room: espacio corto. Drive: saturación." },
            { "delayPing", "Ping-pong: las repeticiones rebotan entre izquierda y derecha." },
            { "bypass", "Desactiva el efecto (el sonido original pasa tal cual)." },
            { "macro1", "Caos: aumenta la dispersión de posición y de tono (mapeo inicial; cámbialo en Modulación)." },
            { "macro2", "Nube: granos más largos y más densos (mapeo inicial)." },
            { "macro3", "Espacio: más delay y reverb (mapeo inicial)." },
            { "macro4", "Oscuro: cierra el filtro (mapeo inicial)." } };
        auto it = tips.find (id);
        return it != tips.end() ? utf8 (it->second) : juce::String();
    }
}

//==============================================================================
ModernLook::ModernLook()
{
    setColour (juce::ResizableWindow::backgroundColourId, bg);
    setColour (juce::Slider::textBoxTextColourId, text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, text);
    setColour (juce::TextButton::textColourOffId, muted);
    setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::ComboBox::arrowColourId, muted);
    setColour (juce::PopupMenu::backgroundColourId, field);
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accent);
    setColour (juce::ScrollBar::thumbColourId, edge);
    setColour (juce::TooltipWindow::backgroundColourId, field);
    setColour (juce::TooltipWindow::textColourId, text);
    setColour (juce::TooltipWindow::outlineColourId, edge);
}

void ModernLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                   float start, float end, juce::Slider& s)
{
    auto b = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (3.0f);
    const float dia = juce::jmin (b.getWidth(), b.getHeight()), r = dia * 0.5f;
    const float thick = juce::jmax (2.5f, dia * 0.09f);
    const auto c = b.getCentre();
    const float ar = r - thick * 0.5f;

    auto arc = [&] (float a0, float a1, juce::Colour col, float t, float radius)
    {
        juce::Path p;
        p.addCentredArc (c.x, c.y, radius, radius, 0.0f, a0, a1, true);
        g.setColour (col);
        g.strokePath (p, juce::PathStrokeType (t, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    };

    const float angle = start + pos * (end - start);
    arc (start, end, track, thick, ar);

    const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
    const float from = bipolar ? start + (float) s.valueToProportionOfLength (0.0) * (end - start) : start;
    const auto col = s.isEnabled() ? accent : muted;
    if (std::abs (angle - from) > 0.01f) arc (juce::jmin (from, angle), juce::jmax (from, angle), col, thick, ar);

    const float mod = (float) s.getProperties().getWithDefault ("mod", -1.0f);
    if (mod >= 0.0f && std::abs (mod - pos) > 0.003f)
    {
        const float ma = start + mod * (end - start);
        arc (juce::jmin (angle, ma), juce::jmax (angle, ma), cyan.withAlpha (0.85f), thick * 0.45f, ar + thick * 1.1f);
        g.setColour (cyan);
        g.fillEllipse (c.x + (ar + thick * 1.1f) * std::sin (ma) - 2.5f, c.y - (ar + thick * 1.1f) * std::cos (ma) - 2.5f, 5.0f, 5.0f);
    }

    g.setColour (juce::Colours::white);
    const float tr = thick * 0.8f;
    g.fillEllipse (c.x + ar * std::sin (angle) - tr, c.y - ar * std::cos (angle) - tr, tr * 2.0f, tr * 2.0f);
}

void ModernLook::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool hover, bool)
{
    auto area = b.getLocalBounds().toFloat();
    const bool on = b.getToggleState(), hasText = b.getButtonText().isNotEmpty();

    if (b.getProperties().contains ("big")) // botón grande (Congelar)
    {
        g.setColour (on ? cyan : (hover ? field.brighter (0.15f) : field));
        g.fillRoundedRectangle (area, 8.0f);
        g.setColour (on ? cyan : edge);
        g.drawRoundedRectangle (area.reduced (0.5f), 8.0f, 1.0f);
        g.setColour (on ? juce::Colours::black : text);
        g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
        g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
        return;
    }

    const float pw = 30.0f, ph = 16.0f;
    juce::Rectangle<float> pill (hasText ? area.getX() + 2.0f : area.getCentreX() - pw * 0.5f, area.getCentreY() - ph * 0.5f, pw, ph);
    g.setColour (on ? accent : track);
    g.fillRoundedRectangle (pill, ph * 0.5f);
    g.setColour (juce::Colours::white);
    const float kx = on ? pill.getRight() - ph + 2.0f : pill.getX() + 2.0f;
    g.fillEllipse (kx, pill.getY() + 2.0f, ph - 4.0f, ph - 4.0f);

    if (hasText)
    {
        g.setColour (on ? text : muted);
        g.setFont (juce::FontOptions (12.0f));
        g.drawText (b.getButtonText(), area.withTrimmedLeft (pw + 8.0f).toNearestInt(), juce::Justification::centredLeft);
    }
}

void ModernLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool hover, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    const int f = b.getConnectedEdgeFlags();
    juce::Path p;
    p.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), r.getHeight(), 7.0f, 7.0f,
                           (f & juce::Button::ConnectedOnLeft) == 0, (f & juce::Button::ConnectedOnRight) == 0,
                           (f & juce::Button::ConnectedOnLeft) == 0, (f & juce::Button::ConnectedOnRight) == 0);
    g.setColour (on ? accent : (down ? track : hover ? field.brighter (0.15f) : field));
    g.fillPath (p);
    g.setColour (on ? accent : edge);
    g.strokePath (p, juce::PathStrokeType (1.0f));
}

void ModernLook::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (field);
    g.fillRoundedRectangle (r, 7.0f);
    g.setColour (edge);
    g.drawRoundedRectangle (r, 7.0f, 1.0f);
    juce::Path a;
    const float cx = (float) w - 14.0f, cy = (float) h * 0.5f;
    a.addTriangle (cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.0f);
    g.setColour (muted);
    g.fillPath (a);
}

//==============================================================================
ParamControl::ParamControl (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& labelText,
                            const juce::String& tip, bool showLabel)
    : paramId (id)
{
    auto* param = s.getParameter (id);
    jassert (param != nullptr);
    const auto tooltip = tip.isNotEmpty() ? tip : labelText;

    for (int d = 0; d < Dest::count; ++d)
        if (id == destInfo (d).id) dest = d;

    if (dynamic_cast<juce::AudioParameterChoice*> (param) != nullptr)       kind = Combo;
    else if (dynamic_cast<juce::AudioParameterBool*> (param) != nullptr)    kind = Toggle;

    if (showLabel && kind != Toggle)
    {
        label.setText (labelText, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (juce::Font (juce::FontOptions (11.0f)));
        label.setColour (juce::Label::textColourId, muted);
        label.setMinimumHorizontalScale (0.6f);
        label.setInterceptsMouseClicks (false, false);
        addAndMakeVisible (label);
    }

    if (kind == Combo)
    {
        auto c = std::make_unique<juce::ComboBox>();
        c->addItemList (static_cast<juce::AudioParameterChoice*> (param)->choices, 1);
        c->setTooltip (tooltip);
        combo = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (s, id, *c);
        widget = std::move (c);
    }
    else if (kind == Toggle)
    {
        auto b = std::make_unique<juce::ToggleButton> (labelText);
        b->setTooltip (tooltip);
        button = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, id, *b);
        widget = std::move (b);
    }
    else
    {
        auto k = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag,
                                                 showLabel ? juce::Slider::TextBoxBelow : juce::Slider::NoTextBox);
        k->setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
        k->setTooltip (tooltip);
        k->setPopupDisplayEnabled (! showLabel, ! showLabel, nullptr);
        slider = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, id, *k);
        k->setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
        widget = std::move (k);
    }
    addAndMakeVisible (*widget);
}

void ParamControl::setModulated (float norm)
{
    if (auto* s = dynamic_cast<juce::Slider*> (widget.get()))
    {
        const float old = (float) s->getProperties().getWithDefault ("mod", -1.0f);
        if (std::abs (old - norm) > 0.002f) { s->getProperties().set ("mod", norm); s->repaint(); }
    }
}

void ParamControl::resized()
{
    auto r = getLocalBounds();
    if (label.isShowing() || label.getParentComponent() != nullptr)
        label.setBounds (r.removeFromTop (14));

    if (kind == Knob)
    {
        auto* s = static_cast<juce::Slider*> (widget.get());
        if (s->getTextBoxPosition() != juce::Slider::NoTextBox)
            s->setTextBoxStyle (juce::Slider::TextBoxBelow, false, juce::jmax (30, juce::jmin (getWidth(), 84)), 14);
        widget->setBounds (r.withSizeKeepingCentre (juce::jmin (r.getWidth(), 84), r.getHeight()));
    }
    else
        widget->setBounds (r.withSizeKeepingCentre (juce::jmin (r.getWidth() - 4, 150), 26).translated (0, kind == Combo ? 4 : 0));
}

Segmented::Segmented (juce::AudioProcessorValueTreeState& s, const juce::String& id)
{
    auto* param = dynamic_cast<juce::AudioParameterChoice*> (s.getParameter (id));
    jassert (param != nullptr);
    const int n = param->choices.size();

    for (int i = 0; i < n; ++i)
    {
        auto* b = buttons.add (new juce::TextButton (param->choices[i]));
        b->setConnectedEdges ((i > 0 ? juce::Button::ConnectedOnLeft : 0) | (i < n - 1 ? juce::Button::ConnectedOnRight : 0));
        b->onClick = [this, i] { attachment->setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (b);
    }
    attachment = std::make_unique<juce::ParameterAttachment> (*param, [this] (float v)
    {
        for (int i = 0; i < buttons.size(); ++i)
            buttons[i]->setToggleState (i == juce::roundToInt (v), juce::dontSendNotification);
    });
    attachment->sendInitialUpdate();
}

void Segmented::resized()
{
    auto r = getLocalBounds();
    const int w = r.getWidth() / juce::jmax (1, buttons.size());
    for (auto* b : buttons) b->setBounds (r.removeFromLeft (w));
}

Card::Card (const juce::String& t, juce::AudioProcessorValueTreeState* s, const char* powerId) : title (t)
{
    setInterceptsMouseClicks (false, true);
    if (s != nullptr && powerId != nullptr)
    {
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (*s, powerId, power);
        power.setTooltip (utf8 ("Activar / desactivar este bloque"));
        addAndMakeVisible (power);
    }
}

void Card::resized() { power.setBounds (getWidth() - 42, 4, 34, 18); }

void Card::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (Theme::card);
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (Theme::edge);
    g.drawRoundedRectangle (r, 10.0f, 1.0f);
    g.setColour (Theme::muted);
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.drawText (title, 12, 6, getWidth() - 60, 14, juce::Justification::centredLeft);
}

//==============================================================================
CloudView::CloudView (GranularProcessor& p) : processor (p)
{
    setTooltip (utf8 ("Arrastra la línea naranja: posición. Bordes de la banda violeta: dispersión. "
                      "Shift + arrastrar: elegir la región que se repite al congelar."));
}

CloudView::Geometry CloudView::geometry() const
{
    Geometry g;
    g.frozen = raw ("freeze") > 0.5f;
    const float s = mod (Dest::freezeStart), e = mod (Dest::freezeEnd);
    g.a = juce::jmin (s, e);
    g.b = juce::jmax (s, e);
    g.pos = mod (Dest::position);
    g.spray = mod (Dest::sprayPos);
    const float span = juce::jmax (0.02f, g.b - g.a);
    const float eff = processor.engine.effectivePosition();
    g.eff = g.frozen ? g.a + eff * span : eff;
    return g;
}

void CloudView::setParam (const char* id, float v)
{
    auto* p = processor.state.getParameter (id);
    p->setValueNotifyingHost (p->convertTo0to1 (v));
}

CloudView::Drag CloudView::hit (float x) const
{
    const auto g = geometry();
    const float w = (float) getWidth();
    const float span = g.frozen ? juce::jmax (0.02f, g.b - g.a) : 1.0f;
    const float upos = g.frozen ? g.a + g.pos * span : g.pos;

    if (g.frozen)
    {
        if (std::abs (x - g.a * w) < 7.0f) return RegionStart;
        if (std::abs (x - g.b * w) < 7.0f) return RegionEnd;
    }
    if (std::abs (x - upos * w) <= 5.0f) return Pos;
    if (std::abs (std::abs (x - upos * w) - g.spray * span * w) <= 7.0f) return Spray;
    return None;
}

void CloudView::mouseMove (const juce::MouseEvent& e)
{
    const auto h = hit ((float) e.x);
    setMouseCursor (h == None ? juce::MouseCursor::NormalCursor : juce::MouseCursor::LeftRightResizeCursor);
}

void CloudView::mouseDown (const juce::MouseEvent& e)
{
    drag = hit ((float) e.x);
    if (drag == None) drag = e.mods.isShiftDown() ? Region : Pos;
    regionAnchor = (float) e.x / (float) getWidth();

    for (auto* id : { "position", "sprayPos", "freezeStart", "freezeEnd" })
        processor.state.getParameter (id)->beginChangeGesture();
    applyDrag (e);
}

void CloudView::mouseDrag (const juce::MouseEvent& e) { applyDrag (e); }

void CloudView::mouseUp (const juce::MouseEvent&)
{
    for (auto* id : { "position", "sprayPos", "freezeStart", "freezeEnd" })
        processor.state.getParameter (id)->endChangeGesture();
    drag = None;
}

void CloudView::applyDrag (const juce::MouseEvent& e)
{
    const float u = juce::jlimit (0.0f, 1.0f, (float) e.x / (float) juce::jmax (1, getWidth()));
    const auto g = geometry();
    const float span = g.frozen ? juce::jmax (0.02f, g.b - g.a) : 1.0f;
    const float upos = g.frozen ? g.a + g.pos * span : g.pos;

    switch (drag)
    {
        case Pos:         setParam ("position", g.frozen ? juce::jlimit (0.0f, 1.0f, (u - g.a) / span) : u); break;
        case Spray:       setParam ("sprayPos", juce::jlimit (0.0f, 0.5f, std::abs (u - upos) / span)); break;
        case RegionStart: setParam ("freezeStart", u); break;
        case RegionEnd:   setParam ("freezeEnd", u); break;
        case Region:      setParam ("freezeStart", juce::jmin (u, regionAnchor));
                          setParam ("freezeEnd", juce::jmax (u, regionAnchor)); break;
        default: break;
    }
}

void CloudView::paint (juce::Graphics& g)
{
    const float w = (float) getWidth(), h = (float) getHeight(), mid = h * 0.5f;
    const auto geo = geometry();
    const float bufferSec = raw ("bufferSec");

    juce::Path clip;
    clip.addRoundedRectangle (getLocalBounds().toFloat(), 12.0f);
    g.reduceClipRegion (clip);

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff12121a), 0, 0, juce::Colour (0xff0d0d14), 0, h, false));
    g.fillAll();

    // Eje de tiempo
    g.setFont (juce::FontOptions (10.0f));
    const int step = juce::jmax (1, (int) std::ceil (bufferSec / 8.0f));
    for (int t = step; t < (int) bufferSec; t += step)
    {
        const float x = (1.0f - (float) t / bufferSec) * w;
        g.setColour (juce::Colours::white.withAlpha (0.04f));
        g.fillRect (x, 0.0f, 1.0f, h);
        g.setColour (muted.withAlpha (0.7f));
        g.drawText (juce::String (-t) + " s", (int) x + 3, (int) h - 16, 40, 12, juce::Justification::left);
    }
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.fillRect (0.0f, mid, w, 1.0f);

    // Región congelada
    g.setColour (cyan.withAlpha (geo.frozen ? 0.14f : 0.04f));
    g.fillRect (geo.a * w, 0.0f, (geo.b - geo.a) * w, h);
    if (geo.frozen)
    {
        g.setColour (cyan);
        g.fillRect (geo.a * w - 1.0f, 0.0f, 2.0f, h);
        g.fillRect (geo.b * w - 1.0f, 0.0f, 2.0f, h);
    }

    // Onda del buffer
    g.setColour (muted.withAlpha (0.55f));
    for (int x = 0; x < getWidth(); x += 2)
    {
        const float pk = juce::jmin (1.0f, processor.engine.peak ((float) x / w)) * h * 0.32f;
        g.fillRect ((float) x, mid - pk, 1.5f, juce::jmax (1.0f, pk * 2.0f));
    }

    // Banda de dispersión y punto de lectura
    const float span = geo.frozen ? juce::jmax (0.02f, geo.b - geo.a) : 1.0f;
    const float upos = geo.frozen ? geo.a + geo.pos * span : geo.pos;
    const float half = geo.spray * span * w;
    g.setColour (accent.withAlpha (0.16f));
    g.fillRect (upos * w - half, 0.0f, half * 2.0f, h);
    g.setColour (accent.withAlpha (0.8f));
    g.fillRect (upos * w - half - 1.0f, 0.0f, 2.0f, h);
    g.fillRect (upos * w + half - 1.0f, 0.0f, 2.0f, h);
    g.fillEllipse (upos * w - half - 5.0f, mid - 5.0f, 10.0f, 10.0f);
    g.fillEllipse (upos * w + half - 5.0f, mid - 5.0f, 10.0f, 10.0f);

    g.setColour (orange);
    g.fillRect (geo.eff * w - 1.0f, 0.0f, 2.0f, h);
    g.fillEllipse (geo.eff * w - 6.0f, 2.0f, 12.0f, 12.0f);

    // Granos: ancho = tamaño, altura = tono, color = estéreo
    g.setFont (juce::FontOptions (9.0f));
    for (int i = 0; i < GranularEngine::maxGrains; ++i)
    {
        const auto gr = processor.engine.grainInfo (i);
        if (! gr.active) continue;
        const float gw = juce::jmax (4.0f, std::abs (gr.w) * w);
        const float y = mid - gr.semis / 24.0f * h * 0.40f;
        const float a = 0.25f + 0.75f * std::sin (juce::MathConstants<float>::pi * juce::jlimit (0.0f, 1.0f, gr.progress));
        const auto col = cyan.interpolatedWith (pink, (gr.pan + 1.0f) * 0.5f).withAlpha (a);
        juce::Rectangle<float> r (gr.x * w - gw * 0.5f, y - 4.0f, gw, 8.0f);
        g.setColour (col);
        g.fillRoundedRectangle (r, 3.0f);
        if (gr.w < 0.0f)
        {
            g.setColour (juce::Colours::white.withAlpha (a));
            g.drawRoundedRectangle (r, 3.0f, 1.0f);
            g.fillRect (r.getX(), r.getY(), 2.0f, r.getHeight());
        }
    }

    g.setColour (muted.withAlpha (0.8f));
    g.drawText ("+24", (int) w - 34, (int) (mid - h * 0.40f) - 6, 30, 12, juce::Justification::right);
    g.drawText ("-24", (int) w - 34, (int) (mid + h * 0.40f) - 6, 30, 12, juce::Justification::right);
    g.drawText ("tono", (int) w - 34, (int) mid - 12, 30, 12, juce::Justification::right);

    // Leyenda
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (10.0f, 20.0f, juce::jmin (w - 20.0f, 640.0f), 24.0f, 6.0f);
    g.setColour (text);
    g.setFont (juce::FontOptions (13.0f));
    g.drawText (caption, 20, 20, (int) juce::jmin (w - 40.0f, 620.0f), 24, juce::Justification::centredLeft);
}

void HelpOverlay::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xee0b0b10));
    g.fillRoundedRectangle (r, 12.0f);
    g.setColour (accent);
    g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
    g.drawText (utf8 ("¿Cómo funciona?"), 28, 16, 400, 26, juce::Justification::left);

    const char* lines[] = {
        "1.  El plugin graba sin parar los últimos segundos de tu audio. Es la onda gris.",
        "2.  La línea naranja es el punto de lectura: de ahí se cortan pedacitos muy cortos, los granos.",
        "3.  Cada barra de color es un grano. Ancho = Tamaño, altura = Tono, color = izquierda (cian) o derecha (rosa).",
        "4.  La banda violeta es la Dispersión: los granos nacen al azar dentro de ella.",
        "5.  Con Densidad eliges cuántos granos nacen por segundo. Todos juntos forman el sonido.",
        "6.  CONGELAR deja de grabar y repite la región cian. Shift + arrastrar sobre la pantalla la elige." };
    g.setColour (text);
    g.setFont (juce::FontOptions (14.0f));
    int y = 54;
    for (auto* l : lines) { g.drawText (utf8 (l), 28, y, getWidth() - 56, 24, juce::Justification::left); y += 30; }

    g.setColour (muted);
    g.setFont (juce::FontOptions (12.0f));
    g.drawText (utf8 ("Clic para cerrar. Puedes volver a abrir esta ayuda con el botón ?"), 28, getHeight() - 30, getWidth() - 56, 18, juce::Justification::left);
}

//==============================================================================
ModMatrix::ModMatrix (juce::AudioProcessorValueTreeState& s)
{
    static const char* suffix[columns] = { "m1", "m2", "m3", "m4", "env", "lfoDepth", "lfoRate", "lfoShape" };
    static const char* what[columns] = { "Macro 1", "Macro 2", "Macro 3", "Macro 4", "la envolvente de entrada",
                                         "la profundidad del LFO", "la velocidad del LFO", "la forma del LFO" };
    for (int d = 0; d < Dest::count; ++d)
        for (int c = 0; c < columns; ++c)
        {
            auto tip = utf8 ("Cuánto mueve ") + what[c] + " a " + labelFor (destInfo (d).id) + utf8 (" (−1 a +1; 0 = nada)");
            if (c >= 5) tip = utf8 ("LFO de ") + labelFor (destInfo (d).id) + ": " + what[c];
            addAndMakeVisible (cells.add (new ParamControl (s, Params::modId (d, suffix[c]), {}, tip, false)));
        }
}

void ModMatrix::paint (juce::Graphics& g)
{
    static const char* heads[columns] = { "Macro 1", "Macro 2", "Macro 3", "Macro 4", "Envolvente", "LFO prof.", "LFO vel.", "LFO forma" };
    const int cw = (getWidth() - labelW) / columns;
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.setColour (Theme::accent);
    for (int c = 0; c < columns; ++c)
        g.drawText (utf8 (heads[c]), labelW + c * cw, 0, cw, headerH, juce::Justification::centred);

    for (int d = 0; d < Dest::count; ++d)
    {
        if (d % 2 == 0)
        {
            g.setColour (Theme::card);
            g.fillRoundedRectangle (4.0f, (float) (headerH + d * rowH), (float) getWidth() - 8.0f, (float) rowH - 2.0f, 8.0f);
        }
        g.setColour (Theme::text);
        g.setFont (juce::FontOptions (13.0f));
        g.drawText (labelFor (destInfo (d).id), 14, headerH + d * rowH, labelW - 14, rowH, juce::Justification::centredLeft);
    }
}

void ModMatrix::resized()
{
    const int cw = (getWidth() - labelW) / columns;
    for (int i = 0; i < cells.size(); ++i)
        cells[i]->setBounds (labelW + (i % columns) * cw, headerH + (i / columns) * rowH + 2, cw, rowH - 6);
}

//==============================================================================
void GranularEditor::Content::paint (juce::Graphics& g)
{
    g.setColour (Theme::accent);
    g.setFont (juce::FontOptions (21.0f, juce::Font::bold));
    g.drawText (juce::String (JucePlugin_Name).toUpperCase(), 18, 8, 280, 32, juce::Justification::centredLeft);
    if (owner != nullptr)
    {
        g.setColour (Theme::field);
        g.fillRoundedRectangle (owner->meterArea.toFloat(), 4.0f);
        g.setColour (owner->meter > 1.0f ? juce::Colours::red : Theme::cyan);
        g.fillRoundedRectangle (owner->meterArea.toFloat().withWidth (owner->meterArea.getWidth() * juce::jmin (1.0f, owner->meter)), 4.0f);
    }
}

ParamControl* GranularEditor::knob (const char* id)
{
    auto* c = controls.add (new ParamControl (processor.state, id, labelFor (id), tipFor (id)));
    content.addAndMakeVisible (c);
    byId[id] = c;
    return c;
}

GranularEditor::GranularEditor (GranularProcessor& p)
    : AudioProcessorEditor (p), processor (p),
      cFiltro (new Card ("FILTRO", &p.state, "filterOn")), cDelay (new Card ("DELAY", &p.state, "delayOn")),
      cReverb (new Card ("REVERB / DRIVE", &p.state, "fx3On")), cEnv (new Card ("ENVOLVENTE DE ENTRADA")),
      cloud (p), modeSegments (p.state, "mode"), matrix (p.state)
{
    setLookAndFeel (&look);
    content.owner = this;
    addAndMakeVisible (content);

    // Orden de dibujo: tarjetas primero, controles encima
    for (auto* c : { &gGrano, &gTono, &gEspacio, &gCaracter, &gFuente, &gMacros, &gSalida })
        { content.addAndMakeVisible (c); playItems.push_back (c); }
    for (auto* c : { cFiltro.get(), cDelay.get(), cReverb.get() })
        { content.addAndMakeVisible (c); playItems.push_back (c); }
    content.addAndMakeVisible (*cEnv); modItems.push_back (cEnv.get());

    // Cabecera
    const char* tabNames[] = { "Tocar", "Modulación" };
    for (int i = 0; i < 2; ++i)
    {
        tabButtons[i].setButtonText (utf8 (tabNames[i]));
        tabButtons[i].setClickingTogglesState (true);
        tabButtons[i].setRadioGroupId (77);
        tabButtons[i].setConnectedEdges ((i > 0 ? juce::Button::ConnectedOnLeft : 0) | (i < 1 ? juce::Button::ConnectedOnRight : 0));
        tabButtons[i].onClick = [this, i] { setTab ((Tab) i); };
        content.addAndMakeVisible (tabButtons[i]);
    }
    tabButtons[0].setToggleState (true, juce::dontSendNotification);
    helpButton.setTooltip (utf8 ("Cómo funciona"));
    content.addAndMakeVisible (helpButton);

    bypassButton.getProperties().set ("big", true);
    bypassButton.setTooltip (utf8 ("Bypass: el sonido original pasa sin procesar"));
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.state, "bypass", bypassButton);
    content.addAndMakeVisible (bypassButton);
    abButton.setTooltip (utf8 ("A/B: guarda tus ajustes actuales y salta a otra versión para comparar"));
    abButton.onClick = [this]
    {
        auto& pr = processor;
        pr.abSlot[pr.abActive] = pr.state.copyState();
        pr.abActive = 1 - pr.abActive;
        if (pr.abSlot[pr.abActive].isValid()) pr.state.replaceState (pr.abSlot[pr.abActive].createCopy());
        abButton.setButtonText (pr.abActive == 0 ? "A" : "B");
        refreshPresets();
    };
    content.addAndMakeVisible (abButton);

    presetBox.setTextWhenNothingSelected ("Preset");
    presetBox.onChange = [this] { choosePreset(); };
    content.addAndMakeVisible (presetBox);
    prevButton.onClick = [this] { stepPreset (-1); };
    nextButton.onClick = [this] { stepPreset (1); };
    saveButton.onClick = [this] { savePreset(); };
    randomButton.onClick = [this]
    {
        Presets::randomize (processor.state);
        presetBox.setSelectedId (0, juce::dontSendNotification);
        presetBox.setTextWhenNothingSelected ("Aleatorio");
    };
    saveButton.setTooltip (utf8 ("Guarda tus ajustes como preset de usuario"));
    randomButton.setTooltip (utf8 ("Genera un sonido nuevo al azar dentro de rangos útiles"));
    prevButton.setTooltip ("Preset anterior"); nextButton.setTooltip ("Preset siguiente");
    for (auto* b : { &prevButton, &nextButton, &saveButton, &randomButton }) content.addAndMakeVisible (*b);
    refreshPresets();

    // Pantalla principal
    content.addAndMakeVisible (cloud);
    playItems.push_back (&cloud);
    content.addAndMakeVisible (modeSegments);
    playItems.push_back (&modeSegments);
    modeDescription.setColour (juce::Label::textColourId, Theme::muted);
    modeDescription.setFont (juce::Font (juce::FontOptions (13.0f)));
    modeDescription.setJustificationType (juce::Justification::centredLeft);
    content.addAndMakeVisible (modeDescription);
    playItems.push_back (&modeDescription);

    freezeButton.getProperties().set ("big", true);
    freezeButton.setTooltip (utf8 ("Congelar: deja de grabar y repite la región cian de la pantalla"));
    freezeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.state, "freeze", freezeButton);
    content.addAndMakeVisible (freezeButton);
    playItems.push_back (&freezeButton);

    // Controles de "Tocar"
    for (auto* id : { "size", "density", "shape", "sprayPos",
                      "coarse", "sprayPitch", "quantize", "scale", "root",
                      "spatMode", "spatRate", "spatDepth", "sprayPan",
                      "reverse", "probability", "octave", "feedback",
                      "bufferSec", "scan", "layers", "detune", "layerOffset", "division", "trigger", "transSens",
                      "macro1", "macro2", "macro3", "macro4", "mix", "output", "width",
                      "fine", "grainGain", "pan", "delayPing",
                      "filterType", "cutoff", "reso", "filterMix",
                      "delayTime", "delayFb", "delayMix", "delaySync", "delayDiv",
                      "fx3Type", "fx3Amount", "fx3Tone", "fx3Mix" })
        playItems.push_back (knob (id));

    // Controles de la pestaña Modulación
    for (auto* id : { "envAttack", "envRelease", "envGain" })
        modItems.push_back (knob (id));

    viewport.setViewedComponent (&matrix, false);
    viewport.setScrollBarsShown (true, false);
    content.addChildComponent (viewport);

    help.onDismiss = [this]
    {
        help.setVisible (false);
        processor.state.state.setProperty ("helpSeen", true, nullptr);
    };
    helpButton.onClick = [this]
    {
        tabButtons[0].setToggleState (true, juce::sendNotificationSync);
        help.setVisible (! help.isVisible());
    };
    content.addChildComponent (help);
    help.setVisible (! (bool) processor.state.state.getProperty ("helpSeen", false));

    setResizable (true, true);
    setResizeLimits (860, 538, 1920, 1200);
    getConstrainer()->setFixedAspectRatio ((double) W / H);
    setSize (W, H);
    byId["root"]->customWeight = 1.3f;
    byId["delayPing"]->customWeight = 1.9f;
    byId["delaySync"]->customWeight = 1.7f;
    byId["quantize"]->customWeight = 2.1f;
    byId["filterType"]->customWeight = 1.6f;
    layoutAll();
    setTab (Play);
    startTimerHz (30);
}

GranularEditor::~GranularEditor() { setLookAndFeel (nullptr); }

void GranularEditor::resized()
{
    content.setTransform ({});
    content.setBounds (0, 0, W, H);
    content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) W));
}

void GranularEditor::layoutCard (Card& c, std::vector<ParamControl*> items)
{
    auto inner = c.getBounds().reduced (6, 0).withTrimmedTop (24).withTrimmedBottom (6);
    float total = 0.0f;
    for (auto* i : items) if (i->isVisible()) total += i->weight();
    float x = (float) inner.getX();
    for (auto* i : items)
    {
        if (! i->isVisible()) continue;
        const float w = (float) inner.getWidth() * i->weight() / juce::jmax (0.1f, total);
        i->setBounds (juce::Rectangle<float> (x, (float) inner.getY(), w, (float) inner.getHeight()).toNearestInt());
        x += w;
    }
}

void GranularEditor::layoutAll()
{
    const int mode = (int) processor.state.getRawParameterValue ("mode")->load();
    lastMode = mode;
    lastSync = processor.state.getRawParameterValue ("delaySync")->load() > 0.5f;

    // Cabecera
    for (int i = 0; i < 2; ++i) tabButtons[i].setBounds (430 + i * 120, 9, 120, 30);
    meterArea = { 760, 20, 330, 8 };
    abButton.setBounds (1104, 9, 40, 30);
    bypassButton.setBounds (1152, 9, 74, 30);
    helpButton.setBounds (1234, 9, 34, 30);
    prevButton.setBounds (16, 50, 30, 28);
    presetBox.setBounds (50, 50, 330, 28);
    nextButton.setBounds (384, 50, 30, 28);
    saveButton.setBounds (426, 50, 84, 28);
    randomButton.setBounds (518, 50, 96, 28);

    // Pantalla principal (modo Fragments): visor grande a la izquierda, macros y salida a la derecha
    cloud.setBounds (16, 88, 860, 320);
    help.setBounds (cloud.getBounds());
    modeSegments.setBounds (16, 416, 330, 36);
    modeDescription.setBounds (358, 416, 372, 36);
    freezeButton.setBounds (732, 416, 144, 36);
    gMacros.setBounds (888, 88, 376, 150);
    gSalida.setBounds (888, 246, 376, 162);

    // Fila de módulos
    gGrano.setBounds (16, 460, 276, 150);
    gTono.setBounds (300, 460, 400, 150);
    gEspacio.setBounds (708, 460, 320, 150);
    gCaracter.setBounds (1036, 460, 228, 150);
    layoutCard (gGrano,    { byId["size"], byId["density"], byId["shape"], byId["sprayPos"], byId["grainGain"] });
    layoutCard (gTono,     { byId["coarse"], byId["fine"], byId["sprayPitch"], byId["quantize"], byId["scale"], byId["root"] });
    layoutCard (gEspacio,  { byId["spatMode"], byId["spatRate"], byId["spatDepth"], byId["sprayPan"], byId["pan"] });
    layoutCard (gCaracter, { byId["reverse"], byId["probability"], byId["octave"], byId["feedback"] });
    layoutCard (gMacros,   { byId["macro1"], byId["macro2"], byId["macro3"], byId["macro4"] });
    layoutCard (gSalida,   { byId["mix"], byId["output"], byId["width"] });

    // Fila de efectos. "Fuente" muestra solo lo que usa el modo actual
    gFuente.setBounds (16, 618, 330, 166);
    cFiltro->setBounds (354, 618, 240, 166);
    cDelay->setBounds (602, 618, 392, 166);
    cReverb->setBounds (1002, 618, 262, 166);
    const char* texture[] = { "layers", "detune", "layerOffset" };
    const char* rhythmic[] = { "division", "trigger", "transSens" };
    for (auto* id : texture)  byId[id]->setVisible (tab == Play && mode == 1);
    for (auto* id : rhythmic) byId[id]->setVisible (tab == Play && mode == 2);
    layoutCard (gFuente, { byId["bufferSec"], byId["scan"], byId["layers"], byId["detune"], byId["layerOffset"],
                           byId["division"], byId["trigger"], byId["transSens"] });

    static const char* desc[] = {
        "Clásico: granos sueltos que salen de un punto del audio grabado. Es el modo más directo.",
        "Textura: granos más largos y densos, apilados en capas desafinadas. Suena ancho, como un coro.",
        "Rítmico: los granos se disparan con el tempo del proyecto o en cada golpe del audio." };
    modeDescription.setText (utf8 (desc[juce::jlimit (0, 2, mode)]), juce::dontSendNotification);

    // Con Sync tempo el delay usa la división; sin él, el tiempo en ms
    byId["delayTime"]->setVisible (tab == Play && ! lastSync);
    byId["delayDiv"]->setVisible (tab == Play && lastSync);
    layoutCard (*cFiltro,  { byId["filterType"], byId["cutoff"], byId["reso"], byId["filterMix"] });
    layoutCard (*cDelay,   { byId["delayTime"], byId["delayDiv"], byId["delayFb"], byId["delayMix"], byId["delaySync"], byId["delayPing"] });
    layoutCard (*cReverb,  { byId["fx3Type"], byId["fx3Amount"], byId["fx3Tone"], byId["fx3Mix"] });

    // Modulación: envolvente arriba, matriz debajo
    cEnv->setBounds (16, 88, 420, 130);
    layoutCard (*cEnv, { byId["envAttack"], byId["envRelease"], byId["envGain"] });
    viewport.setBounds (16, 226, 1248, 558);
    matrix.setSize (1248 - viewport.getScrollBarThickness(), ModMatrix::headerH + Dest::count * ModMatrix::rowH);
}

void GranularEditor::setTab (Tab t)
{
    tab = t;
    for (auto* c : playItems) c->setVisible (t == Play);
    for (auto* c : modItems)  c->setVisible (t == Mod);
    viewport.setVisible (t == Mod);
    if (t != Play) help.setVisible (false);
    layoutAll();
    for (int i = 0; i < 2; ++i) tabButtons[i].setToggleState (i == (int) t, juce::dontSendNotification);
    content.repaint();
}

juce::String GranularEditor::describe() const
{
    auto& s = processor.state;
    auto v = [&] (const char* id) { return s.getRawParameterValue (id)->load(); };
    auto m = [&] (Dest::ID d) { return processor.modOut[(size_t) d].load(); };
    const int mode = (int) v ("mode");
    const bool frozen = v ("freeze") > 0.5f;
    const float size = m (Dest::size);

    juce::String t;
    if (frozen)
    {
        const float len = (m (Dest::freezeEnd) - m (Dest::freezeStart));
        t = utf8 ("Congelado: repite una región de ") + juce::String (std::abs (len) * v ("bufferSec"), 1) + " s";
    }
    else
        t = utf8 ("Lee audio de hace ") + juce::String ((1.0f - processor.engine.effectivePosition()) * v ("bufferSec"), 1) + " s";

    if (mode == 2)
        t += (v ("trigger") > 0.5f ? utf8 (" · un grano por golpe") : utf8 (" · un grano cada ") + s.getParameter ("division")->getCurrentValueAsText());
    else
        t += " · " + juce::String (m (Dest::density) * (mode == 1 ? 2.0f : 1.0f), 0) + " granos/s";
    t += " · " + juce::String ((int) (size * (mode == 1 ? 1.5f : 1.0f))) + " ms";
    if (mode == 1) t += utf8 (" · ") + juce::String ((int) v ("layers")) + " capas";
    return t + "  (" + juce::String (processor.engine.activeCount()) + " activos)";
}

void GranularEditor::timerCallback()
{
    meter = juce::jmax (processor.level.load(), meter * 0.85f);
    content.repaint (meterArea.expanded (2));

    if ((int) processor.state.getRawParameterValue ("mode")->load() != lastMode
        || (processor.state.getRawParameterValue ("delaySync")->load() > 0.5f) != lastSync)
        layoutAll();

    if (tab == Mod) return;
    cloud.setCaption (describe());
    if (tab == Play) cloud.repaint();

    for (auto* c : controls)
    {
        if (! c->isVisible() || c->dest < 0) continue;
        auto* param = processor.state.getParameter (c->paramId);
        const float base = param->getValue();
        const float mod = param->convertTo0to1 (processor.modOut[(size_t) c->dest].load());
        c->setModulated (std::abs (mod - base) > 0.003f ? mod : -1.0f);
    }
}

int GranularEditor::presetIdFor (const juce::String& name) const
{
    int id = 1;
    for (auto& p : Presets::factory()) { if (name == p.name) return id; ++id; }
    for (int i = 0; i < userPresets.size(); ++i)
        if (name == userPresets[i].getFileNameWithoutExtension()) return 1000 + i;
    return 0;
}

void GranularEditor::refreshPresets()
{
    presetBox.clear (juce::dontSendNotification);
    auto* root = presetBox.getRootMenu();

    // Presets de fábrica agrupados por categoría
    juce::String category;
    juce::PopupMenu sub;
    int id = 1;
    for (auto& p : Presets::factory())
    {
        if (juce::String (p.category) == "Init") { root->addItem (id++, p.name); continue; }
        if (category != p.category)
        {
            if (category.isNotEmpty()) root->addSubMenu (category, sub);
            sub = juce::PopupMenu();
            category = p.category;
        }
        sub.addItem (id++, p.name);
    }
    if (category.isNotEmpty()) root->addSubMenu (category, sub);

    userPresets = Presets::userFolder().findChildFiles (juce::File::findFiles, false, "*.xml");
    userPresets.sort();
    if (! userPresets.isEmpty())
    {
        juce::PopupMenu user;
        for (int i = 0; i < userPresets.size(); ++i)
            user.addItem (1000 + i, userPresets[i].getFileNameWithoutExtension());
        root->addSubMenu ("Usuario", user);
    }

    const int current = presetIdFor (processor.state.state.getProperty ("presetName").toString());
    if (current > 0) presetBox.setSelectedId (current, juce::dontSendNotification);
}

void GranularEditor::choosePreset()
{
    const int id = presetBox.getSelectedId();
    if (id >= 1000)  Presets::load (processor.state, userPresets[id - 1000]);
    else if (id > 0) Presets::loadFactory (processor.state, id - 1);
}

void GranularEditor::stepPreset (int delta)
{
    std::vector<int> ids;
    for (int i = 0; i < (int) Presets::factory().size(); ++i) ids.push_back (i + 1);
    for (int i = 0; i < userPresets.size(); ++i) ids.push_back (1000 + i);
    const auto it = std::find (ids.begin(), ids.end(), presetBox.getSelectedId());
    int pos = it == ids.end() ? (delta > 0 ? -1 : 0) : (int) (it - ids.begin());
    pos = (pos + delta + (int) ids.size()) % (int) ids.size();
    presetBox.setSelectedId (ids[(size_t) pos], juce::sendNotification);
}

void GranularEditor::savePreset()
{
    Presets::userFolder().createDirectory();
    chooser = std::make_unique<juce::FileChooser> ("Guardar preset", Presets::userFolder().getChildFile ("Mi preset.xml"), "*.xml");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                          | juce::FileBrowserComponent::warnAboutOverwriting,
        [safe = juce::Component::SafePointer<GranularEditor> (this)] (const juce::FileChooser& fc)
        {
            if (safe == nullptr || fc.getResult() == juce::File()) return;
            Presets::save (safe->processor.state, fc.getResult().withFileExtension ("xml"));
            safe->refreshPresets();
        });
}

juce::AudioProcessorEditor* GranularProcessor::createEditor() { return new GranularEditor (*this); }
