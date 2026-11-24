#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::String finishName (Finish f)
{
    switch (f)
    {
        case Finish::Olive:      return "Olive";
        case Finish::AgedCopper: return "Aged Copper";
        case Finish::Silver:
        default:                 return "Silver";
    }
}

juce::PropertiesFile::Options workhorseSettingsOptions()
{
    juce::PropertiesFile::Options o;
    o.applicationName     = "Workhorse67";
    o.filenameSuffix      = ".settings";
    o.folderName          = "Humble Bexar Audio";
    o.osxLibrarySubFolder = "Application Support";
    o.storageFormat       = juce::PropertiesFile::storeAsXML;
    return o;
}

static int loadDefaultFinish()
{
    juce::PropertiesFile f (workhorseSettingsOptions());
    return juce::jlimit (0, kNumFinishes - 1, f.getIntValue ("finish", 0));
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout WorkhorseProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    auto dbText = [] (float v, int) { return (v > 0.04f ? "+" : "") + String (v, 1) + " dB"; };
    auto oneDp  = [] (float v, int) { return String (v, 1); };

    for (int c = 0; c < 2; ++c)
    {
        const String ch = " " + String (c + 1);
        p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ids::input[c], 1 }, "Input Gain" + ch,
            NormalisableRange<float> (-20.0f, 20.0f, 0.1f), 0.0f,
            AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction (dbText)));
        p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ids::threshold[c], 1 }, "Threshold" + ch,
            NormalisableRange<float> (0.0f, 10.0f, 0.01f), 5.0f,
            AudioParameterFloatAttributes().withStringFromValueFunction (oneDp)));
        p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ids::bias[c], 1 }, "DC Threshold" + ch,
            NormalisableRange<float> (0.0f, 10.0f, 0.01f), 5.0f,
            AudioParameterFloatAttributes().withStringFromValueFunction (oneDp)));
        p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { ids::timeConst[c], 1 }, "Time Constant" + ch,
            StringArray { "1", "2", "3", "4", "5", "6" }, 0));
    }

    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { ids::agc, 1 }, "AGC",
        StringArray { "Left/Right", "Lat/Vert" }, 0));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { ids::link, 1 }, "Link", false));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { ids::character, 1 }, "Character",
        StringArray { "Normal", "Optical", "FET", "Insane" }, 0));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ids::output, 1 }, "Output",
        NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction (dbText)));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ids::mix, 1 }, "Mix",
        NormalisableRange<float> (0.0f, 100.0f, 1.0f), 100.0f,
        AudioParameterFloatAttributes().withLabel ("%")
            .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " %"; })));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { ids::power, 1 }, "Power", true));

    return { p.begin(), p.end() };
}

WorkhorseProcessor::WorkhorseProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "WORKHORSE", createLayout())
{
    for (int c = 0; c < 2; ++c)
    {
        pIn[c]   = apvts.getRawParameterValue (ids::input[c]);
        pThr[c]  = apvts.getRawParameterValue (ids::threshold[c]);
        pBias[c] = apvts.getRawParameterValue (ids::bias[c]);
        pTc[c]   = apvts.getRawParameterValue (ids::timeConst[c]);
    }
    pAgc   = apvts.getRawParameterValue (ids::agc);
    pLink  = apvts.getRawParameterValue (ids::link);
    pChar  = apvts.getRawParameterValue (ids::character);
    pOut   = apvts.getRawParameterValue (ids::output);
    pMix   = apvts.getRawParameterValue (ids::mix);
    pPower = apvts.getRawParameterValue (ids::power);

    finish = loadDefaultFinish();
}

bool WorkhorseProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in  = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    if (in != out) return false;
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

workhorse::Params WorkhorseProcessor::readParams() const
{
    workhorse::Params p;
    for (int c = 0; c < 2; ++c)
    {
        p.inputDb[c]   = pIn[c]->load();
        p.threshold[c] = pThr[c]->load();
        p.bias[c]      = pBias[c]->load();
        p.timeConst[c] = juce::jlimit (0, 5, (int) std::lround (pTc[c]->load()));
    }
    p.agc       = (workhorse::AgcMode) juce::jlimit (0, 1, (int) std::lround (pAgc->load()));
    p.link      = pLink->load() > 0.5f;
    p.character = (workhorse::Character) juce::jlimit (0, 3, (int) std::lround (pChar->load()));
    p.outputDb  = pOut->load();
    p.mix       = pMix->load() * 0.01;
    p.power     = pPower->load() > 0.5f;
    return p;
}

void WorkhorseProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    // 2x oversampling, linear-phase so the dry and wet paths stay aligned for Mix
    oversampler = std::make_unique<juce::dsp::Oversampling<float>> (
        2, 1, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
    oversampler->initProcessing ((size_t) samplesPerBlock);
    monoScratch.setSize (2, samplesPerBlock);

    core.setParams (readParams());
    core.prepare (sampleRate * 2.0);
    setLatencySamples ((int) std::lround (oversampler->getLatencyInSamples()));
}

void WorkhorseProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int numCh = juce::jmin (getTotalNumInputChannels(), buffer.getNumChannels());
    if (n == 0 || numCh == 0 || oversampler == nullptr) return;

    core.setParams (readParams());

    // Always run two channels through the oversampler (mono: duplicate)
    juce::AudioBuffer<float>* src = &buffer;
    if (numCh == 1)
    {
        monoScratch.setSize (2, n, false, false, true);
        monoScratch.copyFrom (0, 0, buffer, 0, 0, n);
        monoScratch.copyFrom (1, 0, buffer, 0, 0, n);
        src = &monoScratch;
    }

    juce::dsp::AudioBlock<float> block (src->getArrayOfWritePointers(), 2, (size_t) n);
    auto up = oversampler->processSamplesUp (block);
    core.process (up.getChannelPointer (0), up.getChannelPointer (1), (int) up.getNumSamples());
    oversampler->processSamplesDown (block);

    if (numCh == 1)
        buffer.copyFrom (0, 0, monoScratch, 0, 0, n);

    for (int c = 0; c < 2; ++c)
    {
        const float v = (float) core.takeGrPeak (c);
        float prev = grDb[c].load();
        while (v > prev && ! grDb[c].compare_exchange_weak (prev, v)) {}
    }
}

void WorkhorseProcessor::setFinish (Finish f)
{
    finish = (int) f;
    juce::PropertiesFile file (workhorseSettingsOptions());
    file.setValue ("finish", (int) f);
    file.saveIfNeeded();
}

void WorkhorseProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("finish", finish.load(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void WorkhorseProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (tree.isValid() && tree.hasType (apvts.state.getType()))
        {
            if (tree.hasProperty ("finish"))
                finish = juce::jlimit (0, kNumFinishes - 1, (int) tree.getProperty ("finish"));
            apvts.replaceState (tree);   // the editor picks up a new finish on its timer
        }
    }
}

#if ! WORKHORSE_SNAPSHOT_TOOL
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new WorkhorseProcessor(); }
#endif

juce::AudioProcessorEditor* WorkhorseProcessor::createEditor() { return new WorkhorseEditor (*this); }
