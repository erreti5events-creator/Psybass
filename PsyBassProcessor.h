#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <vector>
#include "PsyBassDSP.h"

class PsyBassProcessor : public juce::AudioProcessor
{
public:
    PsyBassProcessor();
    ~PsyBassProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "PsyBass"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    void loadModel (int index);
    int  getCurrentModel() const { return currentModel.load(); }

    juce::AudioProcessorValueTreeState apvts;

    // oscilloscopio
    static constexpr int kScopeSize = 16384;
    float scopeBuffer[kScopeSize] {};
    std::atomic<int> scopeWrite { 0 };
    std::atomic<float> scopeFreq { 0.0f };
    std::atomic<double> currentSampleRate { 44100.0 };

private:
    void readParams();
    void handleMidi (const juce::MidiMessage& m);

    psy::Engine engine;
    psy::EngineParams params;
    std::array<std::atomic<float>*, psy::pCount> raw {};
    std::atomic<int> currentModel { 0 };
    std::vector<float> tmpR;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PsyBassProcessor)
};
