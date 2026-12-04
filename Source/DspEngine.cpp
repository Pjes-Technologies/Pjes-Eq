#include "DspEngine.h"
#include <algorithm>
#include <cmath>

namespace
{
constexpr double kPi = 3.14159265358979323846;
constexpr double kCeilingDb = -1.0;
constexpr double kLookaheadSec = 0.005; // 5 ms
constexpr double kReleaseSec = 0.080;   // 80 ms
}

DspEngine::DspEngine()
{
    reset();
}

void DspEngine::prepare(double sampleRate, int samplesPerBlock, int numChannels)
{
    sampleRateHz = sampleRate > 1000.0 ? sampleRate : 44100.0;
    maxBlockSize = std::max(1, samplesPerBlock);
    activeChannels = std::clamp(numChannels, 1, 2);

    lookaheadSamples = std::max(1, static_cast<int>(std::ceil(sampleRateHz * kLookaheadSec)));
    lookaheadBuffer.assign(2, std::vector<float>(static_cast<size_t>(lookaheadSamples + 4), 0.0f));
    lookaheadWritePos = 0;

    reset();
}

void DspEngine::reset()
{
    for (auto& perBand : bandStates)
        for (auto& st : perBand)
            st.reset();

    for (int ch = 0; ch < 2; ++ch)
    {
        resFilterState[ch].reset();
        deessFilterState[ch].reset();
    }

    resEnvelope = 0.0f;
    deessEnvelope = 0.0f;
    limiterEnvelope = 0.0f;
    rmsPreSum = 1.0e-6f;
    rmsPostSum = 1.0e-6f;

    for (auto& chBuf : lookaheadBuffer)
        std::fill(chBuf.begin(), chBuf.end(), 0.0f);
    lookaheadWritePos = 0;

    preFifo.fill(0.0f);
    postFifo.fill(0.0f);
    preFifoIndex = 0;
    postFifoIndex = 0;
    preBins.fill(-100.0f);
    postBins.fill(-100.0f);

    inputPeakL.store(0.0f);
    inputPeakR.store(0.0f);
    outputPeakL.store(0.0f);
    outputPeakR.store(0.0f);
    limiterGrDb.store(0.0f);
    autoGainDb.store(0.0f);
    inputClipped.store(false);
    outputClipped.store(false);
}

DspEngine::BiquadCoeffs DspEngine::computeRbjCoeffs(double fs, const BandSettings& band)
{
    BiquadCoeffs c;
    const double nyquist = 0.5 * fs;
    const double f0 = std::clamp(band.freqHz, 20.0, std::min(20000.0, nyquist * 0.98));
    const double q = std::clamp(band.q, 0.1, 18.0);
    const double w0 = 2.0 * kPi * f0 / fs;
    const double cosW0 = std::cos(w0);
    const double sinW0 = std::sin(w0);
    const double alpha = sinW0 / (2.0 * q);

    double a0 = 1.0, a1 = 0.0, a2 = 0.0, b0 = 1.0, b1 = 0.0, b2 = 0.0;

    switch (band.filterType)
    {
        case 1: // Low Cut (High-pass)
            b0 = (1.0 + cosW0) * 0.5;
            b1 = -(1.0 + cosW0);
            b2 = (1.0 + cosW0) * 0.5;
            a0 = 1.0 + alpha;
            a1 = -2.0 * cosW0;
            a2 = 1.0 - alpha;
            break;

        case 2: // High Cut (Low-pass)
            b0 = (1.0 - cosW0) * 0.5;
            b1 = 1.0 - cosW0;
            b2 = (1.0 - cosW0) * 0.5;
            a0 = 1.0 + alpha;
            a1 = -2.0 * cosW0;
            a2 = 1.0 - alpha;
            break;

        case 3: // Low Shelf
        {
            const double A = std::pow(10.0, band.gainDb / 40.0);
            const double twoSqrtAAlpha = 2.0 * std::sqrt(A) * alpha;
            b0 = A * ((A + 1.0) - (A - 1.0) * cosW0 + twoSqrtAAlpha);
            b1 = 2.0 * A * ((A - 1.0) - (A + 1.0) * cosW0);
            b2 = A * ((A + 1.0) - (A - 1.0) * cosW0 - twoSqrtAAlpha);
            a0 = (A + 1.0) + (A - 1.0) * cosW0 + twoSqrtAAlpha;
            a1 = -2.0 * ((A - 1.0) + (A + 1.0) * cosW0);
            a2 = (A + 1.0) + (A - 1.0) * cosW0 - twoSqrtAAlpha;
            break;
        }

        case 4: // High Shelf
        {
            const double A = std::pow(10.0, band.gainDb / 40.0);
            const double twoSqrtAAlpha = 2.0 * std::sqrt(A) * alpha;
            b0 = A * ((A + 1.0) + (A - 1.0) * cosW0 + twoSqrtAAlpha);
            b1 = -2.0 * A * ((A - 1.0) + (A + 1.0) * cosW0);
            b2 = A * ((A + 1.0) + (A - 1.0) * cosW0 - twoSqrtAAlpha);
            a0 = (A + 1.0) - (A - 1.0) * cosW0 + twoSqrtAAlpha;
            a1 = 2.0 * ((A - 1.0) - (A + 1.0) * cosW0);
            a2 = (A + 1.0) - (A - 1.0) * cosW0 - twoSqrtAAlpha;
            break;
        }

        case 5: // Notch
            b0 = 1.0;
            b1 = -2.0 * cosW0;
            b2 = 1.0;
            a0 = 1.0 + alpha;
            a1 = -2.0 * cosW0;
            a2 = 1.0 - alpha;
            break;

        case 6: // Band Pass (constant 0 dB peak)
            b0 = alpha;
            b1 = 0.0;
            b2 = -alpha;
            a0 = 1.0 + alpha;
            a1 = -2.0 * cosW0;
            a2 = 1.0 - alpha;
            break;

        case 0: // Bell (Peaking EQ)
        default:
        {
            const double A = std::pow(10.0, band.gainDb / 40.0);
            b0 = 1.0 + alpha * A;
            b1 = -2.0 * cosW0;
            b2 = 1.0 - alpha * A;
            a0 = 1.0 + alpha / A;
            a1 = -2.0 * cosW0;
            a2 = 1.0 - alpha / A;
            break;
        }
    }

    if (std::abs(a0) > 1.0e-12)
    {
        c.b0 = b0 / a0;
        c.b1 = b1 / a0;
        c.b2 = b2 / a0;
        c.a1 = a1 / a0;
        c.a2 = a2 / a0;
    }

    return c;
}

void DspEngine::pushSpectrumSample(float sample, bool isPost)
{
    if (!isPost)
    {
        preFifo[static_cast<size_t>(preFifoIndex++)] = sample;
        if (preFifoIndex >= fftSize)
        {
            preFifoIndex = 0;
            runFft(preFifo, forwardFft, hannWindow, preBins);
        }
    }
    else
    {
        postFifo[static_cast<size_t>(postFifoIndex++)] = sample;
        if (postFifoIndex >= fftSize)
        {
            postFifoIndex = 0;
            runFft(postFifo, forwardFft, hannWindow, postBins);
        }
    }
}

void DspEngine::runFft(std::array<float, fftSize>& fifo, juce::dsp::FFT& fft,
                       const juce::dsp::WindowingFunction<float>& window,
                       std::array<float, numSpectrumBins>& outBins)
{
    std::array<float, fftSize * 2> fftData {};
    std::copy(fifo.begin(), fifo.end(), fftData.begin());
    window.multiplyWithWindowingTable(fftData.data(), static_cast<size_t>(fftSize));
    fft.performFrequencyOnlyForwardTransform(fftData.data());

    const float scale = 1.0f / static_cast<float>(fftSize);
    for (int i = 0; i < numSpectrumBins; ++i)
    {
        const float mag = std::max(1.0e-7f, fftData[static_cast<size_t>(i)] * scale);
        const float db = 20.0f * std::log10(mag);
        outBins[static_cast<size_t>(i)] = std::clamp(db, -100.0f, 12.0f);
    }
}

void DspEngine::copyPreSpectrum(std::array<float, numSpectrumBins>& dest) const noexcept
{
    dest = preBins;
}

void DspEngine::copyPostSpectrum(std::array<float, numSpectrumBins>& dest) const noexcept
{
    dest = postBins;
}

void DspEngine::process(juce::AudioBuffer<float>& buffer, const ProcessSettings& settings)
{
    const int numChannels = std::min(buffer.getNumChannels(), 2);
    const int numSamples = buffer.getNumSamples();
    if (numChannels <= 0 || numSamples <= 0)
        return;

    float blockInPeakL = 0.0f;
    float blockInPeakR = 0.0f;

    for (int s = 0; s < numSamples; ++s)
    {
        const float sL = buffer.getSample(0, s);
        const float sR = numChannels > 1 ? buffer.getSample(1, s) : sL;
        blockInPeakL = std::max(blockInPeakL, std::abs(sL));
        blockInPeakR = std::max(blockInPeakR, std::abs(sR));
        pushSpectrumSample(0.5f * (sL + sR), false);
    }

    inputPeakL.store(std::max(blockInPeakL, inputPeakL.load() * 0.85f));
    inputPeakR.store(std::max(blockInPeakR, inputPeakR.load() * 0.85f));
    if (blockInPeakL >= 0.999f || blockInPeakR >= 0.999f)
        inputClipped.store(true);

    if (settings.globalBypass)
    {
        float blockOutPeakL = 0.0f;
        float blockOutPeakR = 0.0f;
        for (int s = 0; s < numSamples; ++s)
        {
            const float oL = buffer.getSample(0, s);
            const float oR = numChannels > 1 ? buffer.getSample(1, s) : oL;
            blockOutPeakL = std::max(blockOutPeakL, std::abs(oL));
            blockOutPeakR = std::max(blockOutPeakR, std::abs(oR));
            pushSpectrumSample(0.5f * (oL + oR), true);
        }
        outputPeakL.store(std::max(blockOutPeakL, outputPeakL.load() * 0.85f));
        outputPeakR.store(std::max(blockOutPeakR, outputPeakR.load() * 0.85f));
        limiterGrDb.store(0.0f);
        autoGainDb.store(0.0f);
        return;
    }

    const float inGainLin = std::pow(10.0f, std::clamp(settings.inputGainDb, -24.0f, 24.0f) / 20.0f);

    bool anySolo = false;
    for (int b = 0; b < numBands; ++b)
        if (!settings.bands[static_cast<size_t>(b)].bypass && settings.bands[static_cast<size_t>(b)].solo)
            anySolo = true;

    std::array<BiquadCoeffs, numBands> bandCoeffs;
    for (int b = 0; b < numBands; ++b)
        bandCoeffs[static_cast<size_t>(b)] = computeRbjCoeffs(sampleRateHz, settings.bands[static_cast<size_t>(b)]);

    // Resonance suppression bandpass around ~3.2 kHz
    BandSettings resSpec;
    resSpec.freqHz = 3200.0;
    resSpec.q = 5.5;
    resSpec.gainDb = -6.0 * (std::clamp(settings.resonanceAmount, 0.0f, 100.0f) / 100.0);
    resSpec.filterType = 0;
    const BiquadCoeffs resBaseCoeffs = computeRbjCoeffs(sampleRateHz, resSpec);

    // De-esser bandpass centered at deEsserFreqHz
    BandSettings deessSpec;
    deessSpec.freqHz = std::clamp(static_cast<double>(settings.deEsserFreqHz), 2000.0, 14000.0);
    deessSpec.q = 3.0;
    deessSpec.gainDb = 0.0;
    deessSpec.filterType = 6;
    const BiquadCoeffs deessBandCoeffs = computeRbjCoeffs(sampleRateHz, deessSpec);

    const float ceilingLin = static_cast<float>(std::pow(10.0, kCeilingDb / 20.0));
    const float releaseCoeff = std::exp(-1.0f / static_cast<float>(std::max(1.0, sampleRateHz * kReleaseSec)));
    const float resAmountNorm = std::clamp(settings.resonanceAmount, 0.0f, 100.0f) / 100.0f;
    const float deessThreshLin = std::pow(10.0f, std::clamp(settings.deEsserThresholdDb, -60.0f, 0.0f) / 20.0f);
    const float deessAmountNorm = std::clamp(settings.deEsserAmount, 0.0f, 100.0f) / 100.0f;
    const float outGainLin = std::pow(10.0f, std::clamp(settings.outputGainDb, -24.0f, 24.0f) / 20.0f);

    float maxGrDb = 0.0f;
    float blockOutPeakL = 0.0f;
    float blockOutPeakR = 0.0f;

    for (int s = 0; s < numSamples; ++s)
    {
        float xL = buffer.getSample(0, s) * inGainLin;
        float xR = (numChannels > 1 ? buffer.getSample(1, s) : xL) * inGainLin;

        if (settings.channelMode == 1 && numChannels > 1)
        {
            const float m = 0.5f * (xL + xR);
            xL = m;
            xR = m;
        }

        rmsPreSum = 0.999f * rmsPreSum + 0.001f * (0.5f * (xL * xL + xR * xR));

        float yL = 0.0f;
        float yR = 0.0f;
        int activeBandsCount = 0;

        for (int b = 0; b < numBands; ++b)
        {
            const auto& bs = settings.bands[static_cast<size_t>(b)];
            const auto& bc = bandCoeffs[static_cast<size_t>(b)];
            const float bL = bandStates[static_cast<size_t>(b)][0].processSample(xL, bc);
            const float bR = bandStates[static_cast<size_t>(b)][1].processSample(xR, bc);

            const bool bandEnabled = !bs.bypass && (!anySolo || bs.solo);
            if (bandEnabled)
            {
                yL += bL;
                yR += bR;
                ++activeBandsCount;
            }
        }

        if (activeBandsCount == 0 && !anySolo)
        {
            yL = xL;
            yR = xR;
        }
        else if (activeBandsCount > 1 && !anySolo)
        {
            // Serial cascade across active bands
            float cL = xL;
            float cR = xR;
            for (int b = 0; b < numBands; ++b)
            {
                const auto& bs = settings.bands[static_cast<size_t>(b)];
                if (!bs.bypass)
                {
                    const auto& bc = bandCoeffs[static_cast<size_t>(b)];
                    cL = bandStates[static_cast<size_t>(b)][0].processSample(cL, bc);
                    cR = bandStates[static_cast<size_t>(b)][1].processSample(cR, bc);
                }
            }
            yL = cL;
            yR = cR;
        }

        if (settings.resonanceEnable && resAmountNorm > 0.001f)
        {
            const float probe = 0.5f * (std::abs(resFilterState[0].processSample(yL, resBaseCoeffs))
                                      + std::abs(resFilterState[1].processSample(yR, resBaseCoeffs)));
            resEnvelope = std::max(probe, resEnvelope * releaseCoeff);
            const float atten = 1.0f - std::clamp(resEnvelope * resAmountNorm * 1.5f, 0.0f, 0.5f);
            yL *= atten;
            yR *= atten;
        }

        if (settings.deEsserEnable && deessAmountNorm > 0.001f)
        {
            const float sibL = deessFilterState[0].processSample(yL, deessBandCoeffs);
            const float sibR = deessFilterState[1].processSample(yR, deessBandCoeffs);
            const float sibEnv = 0.5f * (std::abs(sibL) + std::abs(sibR));
            deessEnvelope = std::max(sibEnv, deessEnvelope * releaseCoeff);
            if (deessEnvelope > deessThreshLin)
            {
                const float excess = (deessEnvelope - deessThreshLin) / std::max(0.05f, 1.0f - deessThreshLin);
                const float cut = std::clamp(excess * deessAmountNorm * 0.7f, 0.0f, 0.65f);
                yL -= sibL * cut;
                yR -= sibR * cut;
            }
        }

        rmsPostSum = 0.999f * rmsPostSum + 0.001f * (0.5f * (yL * yL + yR * yR));

        float compGainLin = 1.0f;
        if (settings.autoGainEnable)
        {
            const float rmsPreDb = 10.0f * std::log10(std::max(1.0e-9f, rmsPreSum));
            const float rmsPostDb = 10.0f * std::log10(std::max(1.0e-9f, rmsPostSum));
            const float diffDb = std::clamp(rmsPreDb - rmsPostDb, -12.0f, 12.0f);
            compGainLin = std::pow(10.0f, diffDb / 20.0f);
            autoGainDb.store(diffDb);
        }
        else
        {
            autoGainDb.store(0.0f);
        }

        const float preLimL = yL * compGainLin * outGainLin;
        const float preLimR = yR * compGainLin * outGainLin;

        // Write into 5 ms lookahead buffer & read delayed sample
        const int idx = lookaheadWritePos;
        lookaheadBuffer[0][static_cast<size_t>(idx)] = preLimL;
        lookaheadBuffer[1][static_cast<size_t>(idx)] = preLimR;
        const int readIdx = (idx + 1) % lookaheadSamples;
        const float delayedL = lookaheadBuffer[0][static_cast<size_t>(readIdx)];
        const float delayedR = lookaheadBuffer[1][static_cast<size_t>(readIdx)];
        lookaheadWritePos = (idx + 1) % lookaheadSamples;

        const float peakCandidate = std::max(std::abs(preLimL), std::max(std::abs(preLimR), std::max(std::abs(delayedL), std::abs(delayedR))));
        const float neededGain = peakCandidate > ceilingLin ? (ceilingLin / peakCandidate) : 1.0f;

        if (neededGain < limiterEnvelope)
            limiterEnvelope = neededGain;
        else
            limiterEnvelope = 1.0f - (1.0f - limiterEnvelope) * releaseCoeff;

        const float finalL = std::clamp(delayedL * limiterEnvelope, -ceilingLin, ceilingLin);
        const float finalR = std::clamp(delayedR * limiterEnvelope, -ceilingLin, ceilingLin);

        if (limiterEnvelope < 0.9999f)
        {
            const float grDb = -20.0f * std::log10(std::max(1.0e-6f, limiterEnvelope));
            maxGrDb = std::max(maxGrDb, grDb);
        }

        buffer.setSample(0, s, finalL);
        if (numChannels > 1)
            buffer.setSample(1, s, finalR);

        blockOutPeakL = std::max(blockOutPeakL, std::abs(finalL));
        blockOutPeakR = std::max(blockOutPeakR, std::abs(finalR));
        pushSpectrumSample(0.5f * (finalL + finalR), true);
    }

    outputPeakL.store(std::max(blockOutPeakL, outputPeakL.load() * 0.85f));
    outputPeakR.store(std::max(blockOutPeakR, outputPeakR.load() * 0.85f));
    limiterGrDb.store(maxGrDb);
    if (blockOutPeakL >= 0.999f || blockOutPeakR >= 0.999f)
        outputClipped.store(true);
}
