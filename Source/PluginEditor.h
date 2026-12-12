#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

namespace ui
{
const juce::Colour bg       { 0xff0b0b14 };
const juce::Colour panel    { 0xff151526 };
const juce::Colour edge     { 0xff2a2a48 };
const juce::Colour text     { 0xffc9c9e8 };
const juce::Colour dim      { 0xff3a3a5c };
const juce::Colour accent   { 0xff39ffb0 };   // neon green
const juce::Colour accent2  { 0xffff3df2 };   // neon magenta

struct LookAndFeel : juce::LookAndFeel_V4
{
    LookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float a0, float a1, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
};

struct Knob : juce::Component
{
    Knob (juce::AudioProcessorValueTreeState&, const juce::String& id, const juce::String& name);
    void resized() override;
    juce::Slider slider;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

struct WaveDisplay : juce::Component
{
    explicit WaveDisplay (juce::AudioProcessorValueTreeState& s) : state (s) {}
    void paint (juce::Graphics&) override;
    juce::AudioProcessorValueTreeState& state;
};

struct StepDisplay : juce::Component
{
    StepDisplay (juce::AudioProcessorValueTreeState& s, std::atomic<int>& st) : state (s), step (st) {}
    void paint (juce::Graphics&) override;
    juce::AudioProcessorValueTreeState& state;
    std::atomic<int>& step;
};
} // namespace ui

class PsyRollerEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PsyRollerEditor (PsyRollerProcessor&);
    ~PsyRollerEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    using Knob = ui::Knob;
    Knob* knob (const juce::String& id, const juce::String& name);

    PsyRollerProcessor& proc;
    ui::LookAndFeel lnf;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::map<juce::String, Knob*> byId;

    ui::WaveDisplay wave;
    ui::StepDisplay steps;

    juce::ComboBox presetBox, patternBox, distBox;
    juce::ToggleButton rollToggle { "ROLL" }, resetToggle { "PHASE RESET" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> patternAtt, distAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> rollAtt, resetAtt;

    struct Section { juce::String title; juce::Rectangle<int> area; };
    std::vector<Section> sections;
    int lastProgram = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PsyRollerEditor)
};
