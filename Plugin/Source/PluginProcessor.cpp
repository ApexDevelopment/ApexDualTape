#include "PluginProcessor.h"
#include "GUI/DeckEditor.h"
#include "Presets/PresetManager.h"

namespace
{
void publishPeak (std::atomic<float>& peak, const AudioBuffer<float>& buffer)
{
    const auto magnitude = buffer.getMagnitude (0, buffer.getNumSamples());
    auto previous = peak.load();
    while (magnitude > previous && ! peak.compare_exchange_weak (previous, magnitude))
    {
    }
}

const String inGainTag = "ingain";
const String outGainTag = "outgain";
const String dryWetTag = "drywet";
} // namespace

//==============================================================================
ChowtapeModelAudioProcessor::ChowtapeModelAudioProcessor() : inputFilters (vts),
                                                             midSideController (vts),
                                                             toneControl (vts),
                                                             compressionProcessor (vts),
                                                             hysteresis (vts),
                                                             degrade (vts),
                                                             chewer (vts),
                                                             lossFilter (vts),
                                                             flutter (vts),
                                                             mixGroupsController (vts, this)
{
    chowdsp::ParamUtils::loadParameterPointer (inGainDBParam, vts, inGainTag);
    chowdsp::ParamUtils::loadParameterPointer (outGainDBParam, vts, outGainTag);
    chowdsp::ParamUtils::loadParameterPointer (dryWetParam, vts, dryWetTag);

    presetManager = std::make_unique<PresetManager> (vts);

    PluginHostType hostType;
    if (hostType.isRenoise()) // Renoise has different gain staging, so we handle that here
        toneControl.setDBScale (12.0f);
    else
        toneControl.setDBScale (18.0f);
}

void ChowtapeModelAudioProcessor::addParameters (Parameters& params)
{
    using namespace chowdsp::ParamUtils;
    createGainDBParameter (params, inGainTag, "Input Gain", -30.0f, 6.0f, 0.0f);
    createGainDBParameter (params, outGainTag, "Output Gain", -30.0f, 30.0f, 0.0f);
    createPercentParameter (params, dryWetTag, "Dry/Wet", 1.0f);

    InputFilters::createParameterLayout (params);
    ToneControl::createParameterLayout (params);
    CompressionProcessor::createParameterLayout (params);
    HysteresisProcessor::createParameterLayout (params);
    LossFilter::createParameterLayout (params);
    WowFlutterProcessor::createParameterLayout (params);
    DegradeProcessor::createParameterLayout (params);
    ChewProcessor::createParameterLayout (params);
    MidSideProcessor::createParameterLayout (params);
    MixGroupsController::createParameterLayout (params);
}

void ChowtapeModelAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const auto numChannels = getTotalNumInputChannels();
    setRateAndBufferSizeDetails (sampleRate, samplesPerBlock);

    inGain.prepareToPlay (sampleRate, samplesPerBlock);
    inputFilters.prepareToPlay (sampleRate, samplesPerBlock, numChannels);
    midSideController.prepare (sampleRate, samplesPerBlock);
    toneControl.prepare (sampleRate, numChannels);
    compressionProcessor.prepare (sampleRate, samplesPerBlock, numChannels);
    hysteresis.prepareToPlay (sampleRate, samplesPerBlock, numChannels);
    degrade.prepareToPlay (sampleRate, samplesPerBlock, numChannels);
    chewer.prepare (sampleRate, samplesPerBlock, numChannels);
    lossFilter.prepare ((float) sampleRate, samplesPerBlock, numChannels);

    dryDelay.prepare ({ sampleRate, (uint32) samplesPerBlock, (uint32) numChannels });
    dryDelay.setDelay (calcLatencySamples());

    flutter.prepareToPlay (sampleRate, samplesPerBlock, numChannels);
    outGain.prepareToPlay (sampleRate, samplesPerBlock);

    dryWet.setDryWet (*vts.getRawParameterValue ("drywet") / 100.0f);
    dryWet.reset();
    dryBuffer.setSize (numChannels, samplesPerBlock);

    setLatencySamples (roundToInt (calcLatencySamples()));
}

void ChowtapeModelAudioProcessor::releaseResources()
{
    hysteresis.releaseResources();
}

float ChowtapeModelAudioProcessor::calcLatencySamples() const noexcept
{
    return lossFilter.getLatencySamples() + hysteresis.getLatencySamples() + compressionProcessor.getLatencySamples();
}

bool ChowtapeModelAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (wrapperType == juce::AudioProcessor::WrapperType::wrapperType_LV2)
    {
        return ((layouts.getMainOutputChannelSet() == AudioChannelSet::stereo())
                && (layouts.getMainInputChannelSet() == AudioChannelSet::stereo()));
    }
    else
    {
        return ((! layouts.getMainInputChannelSet().isDiscreteLayout())
                && (! layouts.getMainOutputChannelSet().isDiscreteLayout())
                && (layouts.getMainInputChannelSet() == layouts.getMainOutputChannelSet())
                && (! layouts.getMainInputChannelSet().isDisabled()));
    }
}

void ChowtapeModelAudioProcessor::processBlockBypassed (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;

    dryBuffer.makeCopyOf (buffer, true);
    latencyCompensation();
    buffer.makeCopyOf (dryBuffer, true);
}

void ChowtapeModelAudioProcessor::processAudioBlock (AudioBuffer<float>& buffer)
{
    if (auto* playhead = getPlayHead())
    {
        AudioPlayHead::CurrentPositionInfo info;
        if (playhead->getCurrentPosition (info))
        {
            if (info.bpm > 0.0)
                tempo = info.bpm;
            if (info.timeSigNumerator > 0 && info.timeSigDenominator > 0)
                beatsPerBar = info.timeSigNumerator * 4.0 / info.timeSigDenominator;
        }
    }

    inGain.setGain (Decibels::decibelsToGain (inGainDBParam->getCurrentValue()));
    outGain.setGain (Decibels::decibelsToGain (outGainDBParam->getCurrentValue()));
    dryWet.setDryWet (dryWetParam->getCurrentValue());

    dryBuffer.makeCopyOf (buffer, true);
    inGain.processBlock (buffer);
    inputFilters.processBlock (buffer);

    publishPeak (inputPeak, buffer);

    midSideController.processInput (buffer);
    toneControl.processBlockIn (buffer);
    compressionProcessor.processBlock (buffer);
    hysteresis.processBlock (buffer);
    toneControl.processBlockOut (buffer);
    chewer.processBlock (buffer);
    degrade.processBlock (buffer);
    flutter.processBlock (buffer);
    lossFilter.processBlock (buffer);

    latencyCompensation();

    midSideController.processOutput (buffer);
    inputFilters.processBlockMakeup (buffer);
    outGain.processBlock (buffer);
    dryWet.processBlock (dryBuffer, buffer);

    chowdsp::BufferMath::sanitizeBuffer (buffer);

    publishPeak (outputPeak, buffer);
}

void ChowtapeModelAudioProcessor::latencyCompensation()
{
    // delay dry buffer to avoid phase issues
    const auto latencySampFloat = calcLatencySamples();
    const auto latencySamp = roundToInt (latencySampFloat);
    setLatencySamples (latencySamp);

    // delay makeup block from input filters
    inputFilters.setMakeupDelay (latencySampFloat);

    // For "true bypass" use integer sample delay to avoid delay
    // line interpolation freq. response issues
    if (dryWet.getDryWet() < 0.15f)
    {
        dryDelay.setDelay ((float) latencySamp);
    }
    else
    {
        dryDelay.setDelay (latencySampFloat);
    }

    dsp::AudioBlock<float> block { dryBuffer };
    dryDelay.process (dsp::ProcessContextReplacing<float> { block });
}

AudioProcessorEditor* ChowtapeModelAudioProcessor::createEditor()
{
    return new DeckEditor (*this);
}

void ChowtapeModelAudioProcessor::getStateInformation (MemoryBlock& destData)
{
    auto xml = std::make_unique<XmlElement> ("state");
    xml->setAttribute ("version", chowdsp::VersionUtils::Version (JucePlugin_VersionString).getVersionString());

    auto state = vts.copyState();
    xml->addChildElement (state.createXml().release());
    xml->addChildElement (presetManager->saveXmlState().release());

    copyXmlToBinary (*xml, destData);
}

void ChowtapeModelAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xmlState = getXmlFromBinary (data, sizeInBytes);
    if (xmlState == nullptr)
    {
        // let's check if state was saved with Foley's methods
        auto tree = ValueTree::readFromData (data, size_t (sizeInBytes));
        if (tree.isValid())
            vts.replaceState (tree);

        return;
    }

    if (xmlState->hasAttribute ("version"))
    {
        auto* vtsXml = xmlState->getChildByName (vts.state.getType());
        if (vtsXml == nullptr) // invalid ValueTreeState
            return;

        presetManager->loadXmlState (xmlState->getChildByName (chowdsp::PresetManager::presetStateTag));
        vts.replaceState (ValueTree::fromXml (*vtsXml));
    }
    else
    {
        // state was saved before we started tracking the version with the state,
        // so let's load state the old way...
        if (xmlState->hasTagName (vts.state.getType()))
            vts.replaceState (juce::ValueTree::fromXml (*xmlState));
    }
}

// This creates new instances of the plugin..
AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ChowtapeModelAudioProcessor();
}
