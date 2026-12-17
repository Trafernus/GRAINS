#include "PluginEditor.h"
#include "Presets.h"

namespace
{
    const juce::Colour bg (0xff0e0e13), panelBg (0xff17171f), accent (0xffa66cff), text (0xffd8d6e3);

    juce::String utf8 (const char* s) { return juce::String::fromUTF8 (s); }

    juce::String tipFor (const juce::String& id)
    {
        for (int d = 0; d < Dest::count; ++d)
            if (id == destInfo (d).id) return utf8 (destInfo (d).tip);

        static const std::pair<const char*, const char*> tips[] = {
            { "mode", "Classic: nube; Texture: capas densas; Rhythmic: sincronizado" },
            { "bufferSec", "Cuánto audio pasado pueden leer los granos" },
            { "freeze", "Detiene la grabación y repite la región seleccionada" },
            { "layers", "Voces apiladas por disparo (Texture)" },
            { "division", "División rítmica (Rhythmic)" },
            { "trigger", "Grid: rejilla del host; Transient: ataques del audio" },
            { "transSens", "Sensibilidad del detector de transitorios" },
            { "quantize", "Ajusta el pitch a la escala" },
            { "scale", "Escala de cuantización" }, { "root", "Tónica" },
            { "spatMode", "Trayectoria de paneo de los granos" },
            { "delaySync", "Sincroniza el delay al tempo" },
            { "delayDiv", "División del delay (con Delay Sync)" },
            { "envAttack", "Ataque del seguidor de envolvente" },
            { "envRelease", "Caída del seguidor de envolvente" },
            { "envGain", "Ganancia del seguidor de envolvente" } };

        for (auto& t : tips)
            if (id == t.first) return utf8 (t.second);
        return {};
    }
}

ParamControl::ParamControl (juce::AudioProcessorValueTreeState& s, const juce::String& id,
                            const juce::String& tip, bool showLabel)
{
    auto* param = s.getParameter (id);
    jassert (param != nullptr);
    const auto tooltip = tip.isNotEmpty() ? tip : param->getName (64);

    if (showLabel)
    {
        label.setText (param->getName (32), juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setMinimumHorizontalScale (0.7f);
        addAndMakeVisible (label);
    }

    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (param))
    {
        auto c = std::make_unique<juce::ComboBox>();
        c->addItemList (choice->choices, 1);
        c->setTooltip (tooltip);
        combo = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (s, id, *c);
        widget = std::move (c);
    }
    else if (dynamic_cast<juce::AudioParameterBool*> (param) != nullptr)
    {
        auto b = std::make_unique<juce::ToggleButton> ("On");
        b->setTooltip (tooltip);
        button = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, id, *b);
        widget = std::move (b);
    }
    else
    {
        auto k = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag,
                                                 showLabel ? juce::Slider::TextBoxBelow : juce::Slider::NoTextBox);
        k->setTooltip (tooltip);
        k->setTextBoxStyle (showLabel ? juce::Slider::TextBoxBelow : juce::Slider::NoTextBox, false, 74, 16);
        k->setPopupDisplayEnabled (! showLabel, ! showLabel, nullptr);
        slider = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, id, *k);
        k->setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
        widget = std::move (k);
    }
    addAndMakeVisible (*widget);
}

void ParamControl::resized()
{
    auto r = getLocalBounds();
    if (label.isVisible()) label.setBounds (r.removeFromTop (16));
    if (dynamic_cast<juce::Slider*> (widget.get()) == nullptr)
        r = r.withSizeKeepingCentre (juce::jmin (r.getWidth(), 130), 24);
    widget->setBounds (r);
}

WaveformView::WaveformView (GranularProcessor& p) : processor (p)
{
    setTooltip (utf8 ("Clic: posición. Arrastrar: región de freeze"));
}

void WaveformView::set (const char* id, float v)
{
    auto* p = processor.state.getParameter (id);
    p->setValueNotifyingHost (p->convertTo0to1 (v));
}

void WaveformView::mouseDown (const juce::MouseEvent&) { dragging = false; }

void WaveformView::mouseDrag (const juce::MouseEvent& e)
{
    if (std::abs (e.getDistanceFromDragStartX()) < 4 && ! dragging) return;
    if (! dragging)
    {
        dragging = true;
        for (auto* id : { "freezeStart", "freezeEnd" }) processor.state.getParameter (id)->beginChangeGesture();
    }
    const float a = xToNorm (e.getMouseDownX()), b = xToNorm (e.x);
    set ("freezeStart", juce::jmin (a, b));
    set ("freezeEnd", juce::jmax (a, b));
}

void WaveformView::mouseUp (const juce::MouseEvent& e)
{
    if (dragging)
    {
        for (auto* id : { "freezeStart", "freezeEnd" }) processor.state.getParameter (id)->endChangeGesture();
        return;
    }
    auto* p = processor.state.getParameter ("position");
    p->beginChangeGesture();
    set ("position", xToNorm (e.x));
    p->endChangeGesture();
}

void WaveformView::paint (juce::Graphics& g)
{
    const float w = (float) getWidth(), h = (float) getHeight(), mid = h * 0.5f;
    g.fillAll (panelBg);

    const bool frozen = value ("freeze") > 0.5f;
    const float a = value ("freezeStart"), b = value ("freezeEnd");
    g.setColour (accent.withAlpha (frozen ? 0.25f : 0.08f));
    g.fillRect (juce::jmin (a, b) * w, 0.0f, std::abs (b - a) * w, h);

    g.setColour (text.withAlpha (0.7f));
    for (int x = 0; x < getWidth(); x += 2)
    {
        const float pk = juce::jmin (1.0f, processor.engine.peak ((float) x / w));
        g.drawVerticalLine (x, mid - pk * mid * 0.9f - 0.5f, mid + pk * mid * 0.9f + 0.5f);
    }

    // Marcadores de granos
    g.setColour (accent);
    for (int i = 0; i < GranularEngine::maxGrains; ++i)
    {
        const float m = processor.engine.marker (i);
        if (m >= 0.0f) g.fillEllipse (m * w - 3.0f, 6.0f + (float) (i % 16) * (h - 16.0f) / 16.0f, 6.0f, 6.0f);
    }

    // Playhead (posición base)
    float pos = value ("position");
    if (frozen) pos = juce::jmin (a, b) + pos * std::abs (b - a);
    g.setColour (juce::Colours::orange);
    g.fillRect (juce::jmin (pos * w, w - 2.0f), 0.0f, 2.0f, h);
}

ParamPanel::ParamPanel (juce::AudioProcessorValueTreeState& s)
{
    juce::StringArray ids { "mode", "bufferSec", "freeze", "layers", "division", "trigger", "transSens",
                            "quantize", "scale", "root", "spatMode", "filterType", "filterOn",
                            "delayOn", "delaySync", "delayDiv", "fx3Type", "fx3On", "envAttack", "envRelease", "envGain" };
    for (int d = 0; d < Dest::count; ++d) ids.add (destInfo (d).id);

    for (auto& id : ids)
        addAndMakeVisible (controls.add (new ParamControl (s, id, tipFor (id))));
}

void ParamPanel::resized()
{
    const int cols = 8, cw = getWidth() / cols, ch = 90;
    for (int i = 0; i < controls.size(); ++i)
        controls[i]->setBounds ((i % cols) * cw, (i / cols) * ch, cw, ch - 4);
}

ModMatrix::ModMatrix (juce::AudioProcessorValueTreeState& s)
{
    const char* suffix[columns] = { "m1", "m2", "m3", "m4", "env", "lfoDepth", "lfoRate", "lfoShape" };
    for (int d = 0; d < Dest::count; ++d)
        for (auto* sfx : suffix)
            addAndMakeVisible (cells.add (new ParamControl (s, Params::modId (d, sfx), {}, false)));
}

void ModMatrix::paint (juce::Graphics& g)
{
    static const char* heads[columns] = { "Macro 1", "Macro 2", "Macro 3", "Macro 4", "Env", "LFO Depth", "LFO Rate", "LFO Shape" };
    const int cw = (getWidth() - 120) / columns;
    g.setColour (accent);
    for (int c = 0; c < columns; ++c)
        g.drawText (heads[c], 120 + c * cw, 0, cw, headerH, juce::Justification::centred);

    g.setColour (text);
    for (int d = 0; d < Dest::count; ++d)
        g.drawText (destInfo (d).name, 8, headerH + d * rowH, 112, rowH, juce::Justification::centredLeft);
}

void ModMatrix::resized()
{
    const int cw = (getWidth() - 120) / columns;
    for (int i = 0; i < cells.size(); ++i)
        cells[i]->setBounds (120 + (i % columns) * cw, headerH + (i / columns) * rowH, cw, rowH - 4);
}

GranularEditor::GranularEditor (GranularProcessor& p)
    : AudioProcessorEditor (p), processor (p), waveform (p), panel (p.state), matrix (p.state)
{
    look.setColourScheme (juce::LookAndFeel_V4::getMidnightColourScheme());
    look.setColour (juce::Slider::rotarySliderFillColourId, accent);
    look.setColour (juce::Slider::thumbColourId, text);
    look.setColour (juce::Label::textColourId, text);
    look.setColour (juce::TextButton::buttonOnColourId, accent);
    setLookAndFeel (&look);

    for (auto* b : { &advancedButton, &matrixButton })
    {
        b->setClickingTogglesState (true);
        b->onClick = [this] { updateView(); };
        addAndMakeVisible (*b);
    }
    advancedButton.setTooltip (utf8 ("Todos los parámetros"));
    matrixButton.setTooltip (utf8 ("Macros, envolvente y LFO por parámetro"));
    presetBox.setTextWhenNothingSelected ("Preset");
    presetBox.onChange = [this] { choosePreset(); };
    addAndMakeVisible (presetBox);
    auto step = [this] (int delta)
    {
        const int n = presetBox.getNumItems();
        presetBox.setSelectedItemIndex ((juce::jmax (0, presetBox.getSelectedItemIndex()) + delta + n) % n);
    };
    prevButton.onClick = [step] { step (-1); };
    nextButton.onClick = [step] { step (1); };
    saveButton.onClick = [this] { savePreset(); };
    randomButton.onClick = [this]
    {
        Presets::randomize (processor.state);
        presetBox.setSelectedId (0, juce::dontSendNotification);
        presetBox.setTextWhenNothingSelected ("Random");
    };
    saveButton.setTooltip ("Guardar preset de usuario");
    randomButton.setTooltip (utf8 ("Sonido aleatorio"));
    for (auto* b : { &prevButton, &nextButton, &saveButton, &randomButton })
        addAndMakeVisible (*b);
    refreshPresets();

    addAndMakeVisible (waveform);
    addChildComponent (viewport);
    viewport.setScrollBarsShown (true, false);

    auto make = [&] (juce::OwnedArray<ParamControl>& list, std::initializer_list<const char*> ids)
    {
        for (auto* id : ids)
            addAndMakeVisible (list.add (new ParamControl (p.state, id, tipFor (id))));
    };
    make (top,    { "mode", "freeze", "quantize", "scale", "root", "division" });
    make (knobs,  { "position", "size", "density", "coarse", "reverse", "probability",
                    "octave", "feedback", "mix", "output" });
    make (macros, { "macro1", "macro2", "macro3", "macro4" });

    setSize (940, 660);
    startTimerHz (30);
}

GranularEditor::~GranularEditor() { setLookAndFeel (nullptr); }

void GranularEditor::refreshPresets()
{
    presetBox.clear (juce::dontSendNotification);
    int id = 1;
    for (auto& p : Presets::factory())
        presetBox.addItem (p.name, id++);

    userPresets = Presets::userFolder().findChildFiles (juce::File::findFiles, false, "*.xml");
    userPresets.sort();
    if (! userPresets.isEmpty()) presetBox.addSeparator();
    for (int i = 0; i < userPresets.size(); ++i)
        presetBox.addItem (userPresets[i].getFileNameWithoutExtension(), 1000 + i);

    // Muestra el nombre guardado en el proyecto sin volver a cargarlo
    const auto current = processor.state.state.getProperty ("presetName").toString();
    for (int i = 0; i < presetBox.getNumItems(); ++i)
        if (presetBox.getItemText (i) == current)
            presetBox.setSelectedItemIndex (i, juce::dontSendNotification);
}

void GranularEditor::choosePreset()
{
    const int id = presetBox.getSelectedId();
    if (id >= 1000)   Presets::load (processor.state, userPresets[id - 1000]);
    else if (id > 0)  Presets::loadFactory (processor.state, id - 1);
}

void GranularEditor::savePreset()
{
    Presets::userFolder().createDirectory();
    chooser = std::make_unique<juce::FileChooser> ("Guardar preset",
                  Presets::userFolder().getChildFile ("Mi preset.xml"), "*.xml");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                          | juce::FileBrowserComponent::warnAboutOverwriting,
        [safe = juce::Component::SafePointer<GranularEditor> (this)] (const juce::FileChooser& fc)
        {
            if (safe == nullptr || fc.getResult() == juce::File()) return;
            Presets::save (safe->processor.state, fc.getResult().withFileExtension ("xml"));
            safe->refreshPresets();
        });
}

void GranularEditor::updateView()
{
    const bool matrixOn = matrixButton.getToggleState();
    const bool adv = advancedButton.getToggleState() || matrixOn;
    viewport.setViewedComponent (matrixOn ? static_cast<juce::Component*> (&matrix) : &panel, false);
    viewport.setVisible (adv);
    waveform.setVisible (! adv);
    for (auto* list : { &top, &knobs, &macros })
        for (auto* c : *list) c->setVisible (! adv);
    resized();
    repaint();
}

void GranularEditor::timerCallback()
{
    meter = juce::jmax (processor.level.load(), meter * 0.85f);
    repaint (meterArea);
    if (waveform.isVisible()) waveform.repaint();
}

void GranularEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    g.setColour (accent);
    g.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    g.drawText ("HAUNTED GRAINS", 16, 8, 300, 28, juce::Justification::centredLeft);

    g.setColour (panelBg);
    g.fillRect (meterArea);
    g.setColour (meter > 1.0f ? juce::Colours::red : accent);
    g.fillRect (meterArea.withWidth ((int) ((float) meterArea.getWidth() * juce::jmin (1.0f, meter))));
}

void GranularEditor::resized()
{
    auto r = getLocalBounds().reduced (12);
    auto header = r.removeFromTop (30);
    matrixButton.setBounds (header.removeFromRight (110));
    header.removeFromRight (8);
    advancedButton.setBounds (header.removeFromRight (110));
    meterArea = header.removeFromRight (220).reduced (10, 11);
    r.removeFromTop (8);
    auto bar = r.removeFromTop (28);
    prevButton.setBounds (bar.removeFromLeft (32));
    presetBox.setBounds (bar.removeFromLeft (300).reduced (4, 0));
    nextButton.setBounds (bar.removeFromLeft (32));
    bar.removeFromLeft (12);
    saveButton.setBounds (bar.removeFromLeft (80));
    bar.removeFromLeft (8);
    randomButton.setBounds (bar.removeFromLeft (90));
    r.removeFromTop (8);

    viewport.setBounds (r);
    const int inner = r.getWidth() - viewport.getScrollBarThickness();
    panel.setSize (inner, panel.rows() * 90);
    matrix.setSize (inner, ModMatrix::headerH + Dest::count * ModMatrix::rowH);

    auto row = [] (juce::Rectangle<int> area, juce::OwnedArray<ParamControl>& list)
    {
        const int cw = area.getWidth() / juce::jmax (1, list.size());
        for (auto* c : list) c->setBounds (area.removeFromLeft (cw).reduced (4));
    };
    row (r.removeFromTop (56), top);
    waveform.setBounds (r.removeFromTop (240));
    r.removeFromTop (10);
    row (r.removeFromTop (120), knobs);
    row (r.removeFromTop (120).reduced (140, 0), macros);
}
