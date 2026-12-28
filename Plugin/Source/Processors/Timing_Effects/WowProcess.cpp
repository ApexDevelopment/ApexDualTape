#include "WowProcess.h"

WowProcess::~WowProcess()
{
    depthSlew.clear();
}

void WowProcess::prepare (double sampleRate, int samplesPerBlock, int numChannels)
{
    fs = (float) sampleRate;

    depthSlew.resize ((size_t) numChannels);
    for (auto& dSlew : depthSlew)
    {
        dSlew.reset (sampleRate, 0.05);
        dSlew.setCurrentAndTargetValue (depthSlewMin);
    }

    phase.resize ((size_t) numChannels, 0.0f);

    amp = 1000.0f * 1000.0f / (float) sampleRate;

    ohProc.prepare (sampleRate, samplesPerBlock, numChannels);
}

void WowProcess::prepareBlock (float curDepth, float wowFreq, float wowVar, float wowDrift, int numSamples)
{
    for (auto& dSlew : depthSlew)
        dSlew.setTargetValue (jmax (depthSlewMin, curDepth));

    auto freqAdjust = wowFreq * (1.0f + std::pow (driftRand.nextFloat(), 1.25f) * wowDrift);
    angleDelta = MathConstants<float>::twoPi * freqAdjust / fs;

    ohProc.prepareBlock (wowVar, numSamples);
}
