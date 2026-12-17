#pragma once
#include "PluginProcessor.h"

// Control genérico: knob, combo o toggle según el tipo de parámetro.
class ParamControl : public juce::Component
{
public:
    ParamControl (juce::AudioProcessorValueTreeState&, const juce::String& id,
                  const juce::String& tooltip, bool showLabel = true);
    void resized() override;
private:
    juce::Label label;
    std::unique_ptr<juce::Component> widget;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> combo;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> button;
};

class WaveformView : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit WaveformView (GranularProcessor&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
private:
    float xToNorm (int x) const { return juce::jlimit (0.0f, 1.0f, (float) x / (float) juce::jmax (1, getWidth())); }
    float value (const char* id) const { return processor.state.getRawParameterValue (id)->load(); }
    void set (const char* id, float v);
    GranularProcessor& processor;
    bool dragging = false;
};

// Panel con todos los parámetros
class ParamPanel : public juce::Component
{
public:
    explicit ParamPanel (juce::AudioProcessorValueTreeState&);
    void resized() override;
    int rows() const { return (controls.size() + 7) / 8; }
private:
    juce::OwnedArray<ParamControl> controls;
};

// Matriz: filas = destinos; columnas = fuentes
class ModMatrix : public juce::Component
{
public:
    static constexpr int rowH = 46, headerH = 22, columns = 8;
    explicit ModMatrix (juce::AudioProcessorValueTreeState&);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    juce::OwnedArray<ParamControl> cells;
};

class GranularEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit GranularEditor (GranularProcessor&);
    ~GranularEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    void updateView();
    void refreshPresets();
    void choosePreset();
    void savePreset();

    GranularProcessor& processor;
    juce::LookAndFeel_V4 look;
    juce::TooltipWindow tooltips { this, 500 };
    juce::TextButton advancedButton { "Advanced" }, matrixButton { "Mod Matrix" };
    juce::ComboBox presetBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" }, saveButton { "Save" }, randomButton { "Random" };
    juce::Array<juce::File> userPresets;
    std::unique_ptr<juce::FileChooser> chooser;
    WaveformView waveform;
    juce::OwnedArray<ParamControl> top, knobs, macros;
    ParamPanel panel;
    ModMatrix matrix;
    juce::Viewport viewport;
    juce::Rectangle<int> meterArea;
    float meter = 0.0f;
};
