#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <vector>

class DspEngine
{
public:
    static constexpr int numBands = 8;
    static constexpr int fftOrder = 11;
    static constexpr int fftSize = 1 << fftOrder; // 2048 samples
    static constexpr int numSpectrumBins = fftSize / 2;

    struct BandSettings
    {
        double freqHz = 1000.0;
        double gainDb = 0.0;
        double q = 1.0;
        int filterType = 0; // 0=Bell, 1=LowCut, 2=HighCut, 3=LowShelf, 4=HighShelf, 5=Notch, 6=BandPass
        bool bypass = false;
        bool solo = false;
    };

    struct ProcessSettings
    {
        std::array<BandSettings, numBands> bands;
        float inputGainDb = 0.0f;
        float outputGainDb = 0.0f;
        bool globalBypass = false;
        bool resonanceEnable = false;
        float resonanceAmount = 40.0f;
        bool deEsserEnable = false;
        float deEsserThresholdDb = -38.0f;
        float deEsserAmount = 6.0f;
        float deEsserFreqHz = 6500.0f;
        bool autoGainEnable = false;
        int channelMode = 0;  // 0=Stereo, 1=Mono
        int spectrumMode = 0; // 0=Pre+Post, 1=Pre, 2=Post
        bool aiBalance = false;
    };

    DspEngine();

    void prepare(double sampleRate, int samplesPerBlock, int numChannels);
    void reset();
    void process(juce::AudioBuffer<float>& buffer, const ProcessSettings& settings);

    float getInputPeakL() const noexcept { return inputPeakL.load(); }
    float getInputPeakR() const noexcept { return inputPeakR.load(); }
    float getOutputPeakL() const noexcept { return outputPeakL.load(); }
    float getOutputPeakR() const noexcept { return outputPeakR.load(); }
    float getLimiterGainReductionDb() const noexcept { return limiterGrDb.load(); }
    float getAutoGainCompensationDb() const noexcept { return autoGainDb.load(); }
    bool hasInputClipped() const noexcept { return inputClipped.load(); }
    bool hasOutputClipped() const noexcept { return outputClipped.load(); }

    void copyPreSpectrum(std::array<float, numSpectrumBins>& dest) const noexcept;
    void copyPostSpectrum(std::array<float, numSpectrumBins>& dest) const noexcept;
    double getSampleRate() const noexcept { return sampleRateHz; }
    int getLatencySamples() const noexcept { return lookaheadSamples; }

private:
    struct BiquadCoeffs
    {
        double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
    };

    struct BiquadState
    {
        double z1 = 0.0, z2 = 0.0;
        inline float processSample(float x, const BiquadCoeffs& c) noexcept
        {
            const double xd = static_cast<double>(x);
            const double y = c.b0 * xd + z1;
            z1 = c.b1 * xd - c.a1 * y + z2;
            z2 = c.b2 * xd - c.a2 * y;
            return static_cast<float>(y);
        }
        void reset() noexcept { z1 = z2 = 0.0; }
    };

    static BiquadCoeffs computeRbjCoeffs(double fs, const BandSettings& band);
    void pushSpectrumSample(float sample, bool isPost);
    void runFft(std::array<float, fftSize>& fifo, juce::dsp::FFT& fft,
                const juce::dsp::WindowingFunction<float>& window,
                std::array<float, numSpectrumBins>& outBins);

    double sampleRateHz = 44100.0;
    int maxBlockSize = 512;
    int activeChannels = 2;

    std::array<std::array<BiquadState, 2>, numBands> bandStates;
    BiquadState resFilterState[2];
    BiquadState deessFilterState[2];

    float resEnvelope = 0.0f;
    float deessEnvelope = 0.0f;
    float limiterEnvelope = 0.0f;
    float rmsPreSum = 1.0e-6f;
    float rmsPostSum = 1.0e-6f;

    // 5 ms lookahead delay buffer per channel
    std::vector<std::vector<float>> lookaheadBuffer;
    int lookaheadSamples = 1;
    int lookaheadWritePos = 0;

    // FFT spectrum state
    juce::dsp::FFT forwardFft { fftOrder };
    juce::dsp::WindowingFunction<float> hannWindow { fftSize, juce::dsp::WindowingFunction<float>::hann };
    std::array<float, fftSize> preFifo {};
    std::array<float, fftSize> postFifo {};
    int preFifoIndex = 0;
    int postFifoIndex = 0;
    std::array<float, numSpectrumBins> preBins {};
    std::array<float, numSpectrumBins> postBins {};

    std::atomic<float> inputPeakL { 0.0f };
    std::atomic<float> inputPeakR { 0.0f };
    std::atomic<float> outputPeakL { 0.0f };
    std::atomic<float> outputPeakR { 0.0f };
    std::atomic<float> limiterGrDb { 0.0f };
    std::atomic<float> autoGainDb { 0.0f };
    std::atomic<bool> inputClipped { false };
    std::atomic<bool> outputClipped { false };
};
