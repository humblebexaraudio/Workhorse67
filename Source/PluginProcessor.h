#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "WorkhorseDSP.h"

#include <atomic>

namespace ids
{
    inline const juce::String input[2]     { "in1",   "in2" };
    inline const juce::String threshold[2] { "thr1",  "thr2" };
    inline const juce::String bias[2]      { "bias1", "bias2" };
    inline const juce::String timeConst[2] { "tc1",   "tc2" };
    inline const juce::String agc       = "agc";
    inline const juce::String link      = "link";
    inline const juce::String character = "character";
    inline const juce::String output    = "output";
    inline const juce::String mix       = "mix";
    inline const juce::String power     = "power";
}

enum class Finish : int { Silver = 0, Olive, AgedCopper };
constexpr int kNumFinishes = 3;
juce::String finishName (Finish f);

class WorkhorseProcessor : public juce::AudioProcessor
{
public:
    WorkhorseProcessor();
    ~WorkhorseProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Workhorse 67"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // Gain reduction (dB) per channel, written by the audio thread.
    std::atomic<float> grDb[2] { 0.0f, 0.0f };

    Finish getFinish() const { return (Finish) finish.load(); }
    void   setFinish (Finish f);  // also saved as the default for new instances

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

private:
    workhorse::Params readParams() const;

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    workhorse::Core core;
    juce::AudioBuffer<float> monoScratch;
    std::atomic<int> finish { 0 };

    std::atomic<float>* pIn[2] {};
    std::atomic<float>* pThr[2] {};
    std::atomic<float>* pBias[2] {};
    std::atomic<float>* pTc[2] {};
    std::atomic<float>* pAgc = nullptr;
    std::atomic<float>* pLink = nullptr;
    std::atomic<float>* pChar = nullptr;
    std::atomic<float>* pOut = nullptr;
    std::atomic<float>* pMix = nullptr;
    std::atomic<float>* pPower = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WorkhorseProcessor)
};

// Remembers the last finish picked, for new instances.
juce::PropertiesFile::Options workhorseSettingsOptions();
