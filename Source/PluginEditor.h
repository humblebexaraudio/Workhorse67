#pragma once

#include "PluginProcessor.h"
#include <juce_gui_extra/juce_gui_extra.h>

namespace ui
{
    struct Palette
    {
        juce::Colour paint;        // enamel base colour
        juce::Colour mottle;       // aged-copper mottling (transparent for others)
        juce::Colour patina;       // faint verdigris (transparent for others)
        juce::Colour lettering;
        juce::Colour letterEdge;   // the soft edge that makes the print sit on the paint
        float        flake;        // metallic flake sparkle 0..1
        bool         lightLettering;
    };
    const Palette& palette (Finish f);

    enum class FontKind { Sans, Serif, Condensed };
    juce::Font font (FontKind k, float height);

    constexpr int W = 1200, H = 600;
}

//==============================================================================
class WorkhorseLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
};

//==============================================================================
// Rotary control. Its bounds are the knob plus room for its drop shadow.
class Knob : public juce::Slider
{
public:
    enum class Style { Bakelite, Selector };
    Knob (Style s, float diameter);
    Style style;
    float diameter;
};

// Square push button with an LED above it.
class LedButton : public juce::Button
{
public:
    LedButton (const juce::String& text, juce::Colour ledColour, const std::atomic<float>* power);
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
private:
    juce::Colour led;
    const std::atomic<float>* power;
};

// Chrome bat-handle toggle.
class BatToggle : public juce::Button
{
public:
    BatToggle() : juce::Button ("Power") { setClickingTogglesState (true); }
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
};

// Back-lit needle meter showing gain reduction.
class GrMeter : public juce::Component
{
public:
    explicit GrMeter (const std::atomic<float>* power) : power (power) {}
    void setGr (float db);
    void setChannelName (const juce::String& s) { if (s != name) { name = s; repaint(); } }
    void paint (juce::Graphics&) override;
    float needle = 0.0f;
private:
    const std::atomic<float>* power;
    juce::String name;
};

//==============================================================================
class WorkhorseEditor;

// The faceplate, laid out in a fixed 1200 x 600 space and scaled as a whole.
class Panel : public juce::Component
{
public:
    explicit Panel (WorkhorseProcessor&);
    ~Panel() override;

    void paint (juce::Graphics&) override;
    void resized() override {}
    void mouseDown (const juce::MouseEvent&) override;

    void tick();                  // 30 Hz from the editor
    void setFinish (Finish f, bool remember);
    void setPreviewGr (float a, float b);   // screenshot tool

    struct KnobSpec;

private:
    void renderBackground (float scale);
    void drawScale (juce::Graphics&, const KnobSpec&) const;
    void drawReadouts (juce::Graphics&);
    void drawSwatches (juce::Graphics&);
    void showFinishMenu();
    juce::String readoutText (int knobIndex) const;
    bool powered() const { return pPower->load() > 0.5f; }

    WorkhorseProcessor& proc;
    WorkhorseLookAndFeel lnf;
    Finish finish;
    const std::atomic<float>* pPower;
    const std::atomic<float>* pChar;
    const std::atomic<float>* pAgc;

    juce::Image background;
    float backgroundScale = 0.0f;
    Finish backgroundFinish { Finish::Silver };

    juce::OwnedArray<Knob> knobs;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> sliderAtts;
    juce::OwnedArray<LedButton> characterButtons;
    std::unique_ptr<juce::ParameterAttachment> characterAtt;
    LedButton linkButton;
    BatToggle powerSwitch;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> linkAtt, powerAtt;
    GrMeter meters[2];

    juce::StringArray lastReadouts;
    bool lastPowered = true;
    bool previewMode = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Panel)
};

//==============================================================================
class WorkhorseEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit WorkhorseEditor (WorkhorseProcessor&);
    ~WorkhorseEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); }

    Panel& getPanel() { return panel; }

private:
    void timerCallback() override;
    WorkhorseProcessor& proc;
    Panel panel;
    Finish shownFinish;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WorkhorseEditor)
};
