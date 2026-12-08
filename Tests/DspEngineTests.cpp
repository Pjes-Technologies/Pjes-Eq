#include "DspEngine.h"
#include <juce_core/juce_core.h>
#include <cmath>

namespace
{
bool allFinite(const juce::AudioBuffer<float>& buffer)
{
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
            if (!std::isfinite(buffer.getSample(channel, sample)))
                return false;
    return true;
}

int fail(const juce::String& message)
{
    juce::Logger::writeToLog(message);
    return 1;
}

float measureBellFilterRms(int activeBands)
{
    constexpr double sampleRate = 48000.0;
    constexpr int blockSize = 64;
    constexpr int numBlocks = 400;
    DspEngine engine;
    engine.prepare(sampleRate, blockSize, 2);

    DspEngine::ProcessSettings settings;
    for (auto& band : settings.bands)
        band.bypass = true;

    for (int bandIndex = 0; bandIndex < activeBands; ++bandIndex)
    {
        auto& band = settings.bands[static_cast<size_t>(bandIndex)];
        band.freqHz = 1000.0;
        band.gainDb = 6.0;
        band.q = 1.0;
        band.filterType = 0;
        band.bypass = false;
    }

    juce::AudioBuffer<float> buffer(2, blockSize);
    double sumSquares = 0.0;
    int measuredSamples = 0;
    for (int block = 0; block < numBlocks; ++block)
    {
        for (int sample = 0; sample < blockSize; ++sample)
        {
            const auto absoluteSample = block * blockSize + sample;
            const float value = 0.02f * std::sin(2.0 * juce::MathConstants<double>::pi
                                                * 1000.0 * absoluteSample / sampleRate);
            buffer.setSample(0, sample, value);
            buffer.setSample(1, sample, value);
        }

        engine.process(buffer, settings);
        if (block >= numBlocks - 10)
        {
            for (int sample = 0; sample < blockSize; ++sample)
            {
                const double value = buffer.getSample(0, sample);
                sumSquares += value * value;
                ++measuredSamples;
            }
        }
    }

    return static_cast<float>(std::sqrt(sumSquares / measuredSamples));
}

int measureImpulseDelay()
{
    constexpr double sampleRate = 48000.0;
    constexpr int blockSize = 64;

    DspEngine engine;
    engine.prepare(sampleRate, blockSize, 2);

    DspEngine::ProcessSettings settings;
    for (auto& band : settings.bands)
        band.bypass = true;

    juce::AudioBuffer<float> buffer(2, blockSize);

    for (int block = 0; block < 8; ++block)
    {
        buffer.clear();

        if (block == 0)
        {
            buffer.setSample(0, 0, 0.25f);
            buffer.setSample(1, 0, 0.25f);
        }

        engine.process(buffer, settings);

        for (int sample = 0; sample < blockSize; ++sample)
        {
            if (std::abs(buffer.getSample(0, sample)) > 1.0e-12f)
                return block * blockSize + sample;
        }
    }

    return -1;
}

}

int main()
{
    const float singleBandRms = measureBellFilterRms(1);
    const float doubleBandRms = measureBellFilterRms(2);
    const float cascadeGainRatio = doubleBandRms / singleBandRms;
    if (std::abs(cascadeGainRatio - 2.0f) > 0.04f)
        return fail("Two serial +6 dB bell filters did not produce the expected combined gain.");

    DspEngine engine;
    engine.prepare(48000.0, 64, 2);

    DspEngine::ProcessSettings settings;
    for (auto& band : settings.bands)
    {
        band.freqHz = 1000.0;
        band.gainDb = 0.0;
        band.q = 1.0;
        band.filterType = 0;
        band.bypass = false;
        band.solo = false;
    }

    juce::AudioBuffer<float> buffer(2, 64);
    for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
    {
        const float value = 0.25f * std::sin(2.0f * juce::MathConstants<float>::pi * 1000.0f
                                             * static_cast<float>(sample) / 48000.0f);
        buffer.setSample(0, sample, value);
        buffer.setSample(1, sample, value);
    }

    engine.process(buffer, settings);
    if (!allFinite(buffer))
        return fail("Processed audio contains a non-finite sample.");

    engine.reset();
    juce::AudioBuffer<float> bypassBuffer(2, 64);
    bypassBuffer.clear();
    for (int sample = 0; sample < bypassBuffer.getNumSamples(); ++sample)
    {
        bypassBuffer.setSample(0, sample, 0.5f);
        bypassBuffer.setSample(1, sample, -0.5f);
    }

    const juce::AudioBuffer<float> original(bypassBuffer);
    settings.globalBypass = true;
    engine.process(bypassBuffer, settings);

    for (int channel = 0; channel < bypassBuffer.getNumChannels(); ++channel)
        for (int sample = 0; sample < bypassBuffer.getNumSamples(); ++sample)
            if (std::abs(bypassBuffer.getSample(channel, sample)
                         - original.getSample(channel, sample)) > 1.0e-7f)
                return fail("Global bypass changed the audio buffer.");

    const int measuredDelay = measureImpulseDelay();
    if (measuredDelay != 240)
        return fail("Lookahead impulse delay was not exactly 240 samples at 48 kHz.");

    juce::Logger::writeToLog("PjesProEq DSP tests passed.");
    return 0;
}
