#pragma once
#include <JuceHeader.h>
#include "DSP.h"

class PsyRollerProcessor : public juce::AudioProcessor
{
public:
    PsyRollerProcessor();
    ~PsyRollerProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "PsyRoller"; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::AudioProcessorValueTreeState apvts;

    std::atomic<int> uiStep { -1 };   // current roll step, for the GUI

private:
    void handleMidi (const juce::MidiMessage&, bool hostPlaying);
    void runSequencer (double ppq);
    float param (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    psy::Voice voice;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    juce::AudioBuffer<float> mono;
    psy::HighPass lowCut;

    std::vector<int> held;
    double sr = 44100.0;
    double internalPpq = 0.0;
    long long lastStep = -1;
    double gateOffPpq = 0.0;
    bool gateOpen = false;
    bool rollWasOn = true;

    // per-block cached sequencer settings
    int patIdx = 0;
    float gate = 0.6f, swing = 0.0f;
    bool rollOn = true, phaseReset = true;

    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PsyRollerProcessor)
};
