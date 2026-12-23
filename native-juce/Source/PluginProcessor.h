#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "ArabTuneDSP.h"

class ArabTuneAudioProcessor : public juce::AudioProcessor {
public:
    ArabTuneAudioProcessor();
    ~ArabTuneAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "AM Tuner V3"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Default"; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    arabtune::ArabTuneDSP& getDSP() { return dsp; }
    const arabtune::ArabTuneDSP& getDSP() const { return dsp; }

private:
    arabtune::ArabTuneDSP dsp;
    int lastMaqamIdx = -1;
    std::vector<float> monoOutBuf;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ArabTuneAudioProcessor)
};
