#pragma once

#include "MixGroups/MixGroupsController.h"
#include "Processors/Chew/ChewProcessor.h"
#include "Processors/Compression/CompressionProcessor.h"
#include "Processors/Degrade/DegradeProcessor.h"
#include "Processors/DryWetProcessor.h"
#include "Processors/GainProcessor.h"
#include "Processors/Hysteresis/HysteresisProcessor.h"
#include "Processors/Hysteresis/ToneControl.h"
#include "Processors/Input_Filters/InputFilters.h"
#include "Processors/Loss_Effects/LossFilter.h"
#include "Processors/MidSide/MidSideProcessor.h"
#include "Processors/Timing_Effects/WowFlutterProcessor.h"

#if HAS_CLAP_JUCE_EXTENSIONS
JUCE_BEGIN_IGNORE_WARNINGS_GCC_LIKE ("-Wunused-parameter")
#include "clap-juce-extensions/clap-juce-extensions.h"
JUCE_END_IGNORE_WARNINGS_GCC_LIKE
#endif

class ChowtapeModelAudioProcessor : public chowdsp::PluginBase<ChowtapeModelAudioProcessor>
{
public:
    ChowtapeModelAudioProcessor();

    static void addParameters (Parameters& params);

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processAudioBlock (AudioBuffer<float>&) override;
    void processBlockBypassed (AudioBuffer<float>&, MidiBuffer&) override;
    float calcLatencySamples() const noexcept;

    AudioProcessorEditor* createEditor() override;

    void getStateInformation (MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    const AudioProcessorValueTreeState& getVTS() const { return vts; }
    AudioProcessorValueTreeState& getVTS() { return vts; }
    float takeInputPeak() noexcept { return inputPeak.exchange (0.0f); }
    float takeOutputPeak() noexcept { return outputPeak.exchange (0.0f); }
    double getTempo() const noexcept { return tempo.load(); }
    double getBeatsPerBar() const noexcept { return beatsPerBar.load(); }

private:
    using DryDelayType = chowdsp::DelayLine<float, chowdsp::DelayLineInterpolationTypes::Lagrange5th>;
    void latencyCompensation();

    chowdsp::FloatParameter* inGainDBParam = nullptr;
    chowdsp::FloatParameter* outGainDBParam = nullptr;
    chowdsp::FloatParameter* dryWetParam = nullptr;

    GainProcessor inGain;
    InputFilters inputFilters;
    MidSideProcessor midSideController;
    ToneControl toneControl;
    CompressionProcessor compressionProcessor;
    HysteresisProcessor hysteresis;
    DegradeProcessor degrade;
    ChewProcessor chewer;
    LossFilter lossFilter;
    WowFlutterProcessor flutter;
    DryWetProcessor dryWet;
    DryDelayType dryDelay { 1 << 21 };
    GainProcessor outGain;

    AudioBuffer<float> dryBuffer;
    MixGroupsController mixGroupsController;
    std::atomic<float> inputPeak { 0.0f }, outputPeak { 0.0f };
    std::atomic<double> tempo { 120.0 }, beatsPerBar { 4.0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChowtapeModelAudioProcessor)
};
