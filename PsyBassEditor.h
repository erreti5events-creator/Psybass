#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PsyBassProcessor.h"

namespace psyui
{
namespace col
{
    const juce::Colour bg        { 0xff0b0913 };
    const juce::Colour panel     { 0xff15122a };
    const juce::Colour panelEdge { 0xff2c2552 };
    const juce::Colour track     { 0xff29243f };
    const juce::Colour body      { 0xff1e1a35 };
    const juce::Colour text      { 0xffece9f7 };
    const juce::Colour dim       { 0xff8e87b3 };
    const juce::Colour cyan      { 0xff22f0d0 };
    const juce::Colour magenta   { 0xffff3fb0 };
    const juce::Colour yellow    { 0xfff5e23a };
}

class Look : public juce::LookAndFeel_V4
{
public:
    Look();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
};

using APVTS = juce::AudioProcessorValueTreeState;

class Knob : public juce::Component
{
public:
    Knob (APVTS& s, const juce::String& id, const juce::String& name);
    void resized() override;
private:
    juce::Slider slider;
    juce::Label label;
    std::unique_ptr<APVTS::SliderAttachment> att;
};

class ChoiceCell : public juce::Component
{
public:
    ChoiceCell (APVTS& s, const juce::String& id, const juce::String& name);
    void resized() override;
private:
    juce::ComboBox box;
    juce::Label label;
    std::unique_ptr<APVTS::ComboBoxAttachment> att;
};

class ToggleCell : public juce::Component
{
public:
    ToggleCell (APVTS& s, const juce::String& id, const juce::String& name, const juce::String& buttonText = "ON");
    void resized() override;
private:
    juce::ToggleButton button;
    juce::Label label;
    std::unique_ptr<APVTS::ButtonAttachment> att;
};

class Page : public juce::Component
{
public:
    struct Section
    {
        juce::String title;
        std::vector<juce::Component*> items;
        float weight = 0.0f;
        juce::Component* custom = nullptr;
        juce::Rectangle<int> area;
    };

    int addSection (const juce::String& title, float weight = 0.0f);
    template <class T, class... Args>
    T* add (int section, Args&&... args)
    {
        auto c = std::make_unique<T> (std::forward<Args> (args)...);
        auto* raw = c.get();
        addAndMakeVisible (raw);
        sections[(size_t) section].items.push_back (raw);
        owned.push_back (std::move (c));
        return raw;
    }
    void setCustom (int section, juce::Component* c) { sections[(size_t) section].custom = c; addAndMakeVisible (c); }
    void setRows (std::vector<std::vector<int>> r) { rows = std::move (r); }

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    std::vector<Section> sections;
    std::vector<std::vector<int>> rows;
    std::vector<std::unique_ptr<juce::Component>> owned;
};

class Scope : public juce::Component, private juce::Timer
{
public:
    explicit Scope (PsyBassProcessor& p);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    PsyBassProcessor& proc;
    std::vector<float> data;
    float shownFreq = 0.0f;
    float displayGain = 1.0f;
    juce::ToggleButton autoBtn { "AUTO" };
    juce::Slider zoom;
};
} // namespace psyui

class PsyBassEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PsyBassEditor (PsyBassProcessor&);
    ~PsyBassEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void showPage (int index);
    void selectModel (int index);
    void refreshInfo();

    PsyBassProcessor& proc;
    psyui::Look look;
    psyui::Scope scope;
    psyui::Page modelPage, synthPage;
    juce::TextButton tabModel { "MODEL" }, tabSynth { "SYNTH" }, prevBtn { "<" }, nextBtn { ">" };
    juce::ComboBox modelBox;
    juce::Label infoLabel;
    int shownModel = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PsyBassEditor)
};
