#pragma once
#include <map>
#include "PluginProcessor.h"

namespace Theme
{
    inline const juce::Colour bg { 0xff0b0b10 }, card { 0xff14141c }, edge { 0xff262638 },
        accent { 0xff9a6bff }, cyan { 0xff4fd1c5 }, pink { 0xffff5fa2 }, orange { 0xffffa63d },
        text { 0xffe9e7f4 }, muted { 0xff8b89a3 }, track { 0xff2a2a3c }, field { 0xff1d1d29 };
}

class ModernLook : public juce::LookAndFeel_V4
{
public:
    ModernLook();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
};

// Knob, desplegable o interruptor según el tipo de parámetro.
class ParamControl : public juce::Component
{
public:
    ParamControl (juce::AudioProcessorValueTreeState&, const juce::String& id, const juce::String& label,
                  const juce::String& tooltip, bool showLabel = true);
    float weight() const { return customWeight > 0.0f ? customWeight : kind == Knob ? 1.0f : kind == Combo ? 1.9f : 2.0f; }
    float customWeight = 0.0f;
    void setModulated (float norm01); // < 0 = sin modulación
    void resized() override;

    juce::String paramId;
    int dest = -1;
private:
    enum Kind { Knob, Combo, Toggle } kind = Knob;
    juce::Label label;
    std::unique_ptr<juce::Component> widget;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> combo;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> button;
};

// Botones tipo segmento unidos a un parámetro de opciones.
class Segmented : public juce::Component
{
public:
    Segmented (juce::AudioProcessorValueTreeState&, const juce::String& id);
    void resized() override;
private:
    juce::OwnedArray<juce::TextButton> buttons;
    std::unique_ptr<juce::ParameterAttachment> attachment;
};

class Card : public juce::Component
{
public:
    Card (const juce::String& title, juce::AudioProcessorValueTreeState* s = nullptr, const char* powerId = nullptr);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    juce::String title;
    juce::ToggleButton power;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;
};

class CloudView : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit CloudView (GranularProcessor&);
    void setCaption (const juce::String& c) { caption = c; }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
private:
    enum Drag { None, Pos, Spray, Region, RegionStart, RegionEnd };
    struct Geometry { bool frozen; float a, b, pos, spray, eff; };
    Geometry geometry() const;
    float raw (const char* id) const { return processor.state.getRawParameterValue (id)->load(); }
    float mod (Dest::ID d) const { return processor.modOut[(size_t) d].load(); }
    void setParam (const char* id, float v);
    Drag hit (float x) const;
    void applyDrag (const juce::MouseEvent&);

    GranularProcessor& processor;
    juce::String caption;
    Drag drag = None;
    float regionAnchor = 0.0f;
};

class HelpOverlay : public juce::Component
{
public:
    std::function<void()> onDismiss;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { if (onDismiss) onDismiss(); }
};

class ModMatrix : public juce::Component
{
public:
    static constexpr int rowH = 46, headerH = 24, columns = 8, labelW = 130;
    explicit ModMatrix (juce::AudioProcessorValueTreeState&);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    juce::OwnedArray<ParamControl> cells;
};

class GranularEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    static constexpr int W = 1280, H = 800;
    explicit GranularEditor (GranularProcessor&);
    ~GranularEditor() override;
    void resized() override;
private:
    enum Tab { Play, Mod };

    void timerCallback() override;
    void paint (juce::Graphics& g) override { g.fillAll (Theme::bg); }
    ParamControl* knob (const char* id);
    void layoutAll();
    void layoutCard (Card& c, std::vector<ParamControl*> items);
    void setTab (Tab);
    void refreshPresets();
    void choosePreset();
    void savePreset();
    void stepPreset (int delta);
    int presetIdFor (const juce::String& name) const;
    juce::String describe() const;

    struct Content : juce::Component { void paint (juce::Graphics&) override; GranularEditor* owner = nullptr; } content;

    GranularProcessor& processor;
    ModernLook look;
    juce::TooltipWindow tooltips { this, 400 };
    Tab tab = Play;
    int lastMode = -1;
    bool lastSync = false;
    float meter = 0.0f;

    juce::TextButton tabButtons[2];
    juce::TextButton abButton { "A" };
    juce::ToggleButton bypassButton { "BYPASS" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
    juce::TextButton helpButton { "?" };
    juce::ComboBox presetBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" }, saveButton { "Guardar" }, randomButton { "Aleatorio" };
    juce::Array<juce::File> userPresets;
    std::unique_ptr<juce::FileChooser> chooser;

    Card gGrano { "GRANOS" }, gTono { "TONO" }, gEspacio { "ESPACIO" }, gCaracter { juce::String::fromUTF8 ("CARÁCTER") },
         gFuente { "FUENTE" }, gMacros { "MACROS" }, gSalida { "SALIDA" };
    std::unique_ptr<Card> cFiltro, cDelay, cReverb, cEnv;

    CloudView cloud;
    HelpOverlay help;
    Segmented modeSegments;
    juce::Label modeDescription;
    juce::ToggleButton freezeButton { "CONGELAR" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> freezeAttachment;

    juce::OwnedArray<ParamControl> controls;
    std::map<juce::String, ParamControl*> byId;
    ModMatrix matrix;
    juce::Viewport viewport;
    juce::Component playGroup, soundGroup; // solo para ordenar la visibilidad
    std::vector<juce::Component*> playItems, modItems;
    juce::Rectangle<int> meterArea;
};
