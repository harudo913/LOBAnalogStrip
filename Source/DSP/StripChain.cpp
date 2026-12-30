#include "StripChain.h"
#include <cmath>

namespace lob
{
namespace
{
float dbToGain (float db) { return juce::Decibels::decibelsToGain (db); }
float safeDb (float g) { return juce::Decibels::gainToDecibels (juce::jmax (g, 1.0e-7f)); }
}

void StripChain::prepare (double sampleRate, int maxBlockSize, int channels)
{
    sr = sampleRate; numChannels = juce::jlimit (1, 2, channels);
    stageDry.setSize (numChannels, maxBlockSize); stageWet.setSize (numChannels, maxBlockSize);
    for (auto& s : compStates) { s.dry.setSize (numChannels, maxBlockSize); s.wet.setSize (numChannels, maxBlockSize); }
    reset();
}
void StripChain::reset()
{
    for (auto& s : compStates) { s.envelope = 0.0f; s.gain = 1.0f; s.lastGR = 0.0f; }
    lowCutL.reset(); lowCutR.reset(); lowShelfL.reset(); lowShelfR.reset(); lowMidL.reset(); lowMidR.reset();
    highMidL.reset(); highMidR.reset(); highShelfL.reset(); highShelfR.reset(); airL.reset(); airR.reset();
    driveToneL.reset(); driveToneR.reset();
    for (int ch = 0; ch < 2; ++ch)
    {
        eqLowCut[(size_t) ch].reset(); eqLow[(size_t) ch].reset(); eqLowMid[(size_t) ch].reset();
        eqHighMid[(size_t) ch].reset(); eqHigh[(size_t) ch].reset(); eqAir[(size_t) ch].reset();
    }
}
void StripChain::setCompressorParams (int slot, const CompressorParams& p)
{ if (juce::isPositiveAndBelow (slot, compressorCount)) compParams[(size_t) slot] = p; }
float StripChain::read (std::atomic<float>* p, float fallback) const noexcept
{ return p != nullptr ? p->load (std::memory_order_relaxed) : fallback; }
void StripChain::updateMeter (std::atomic<float>& t, float v) noexcept
{ t.store (juce::jlimit (0.0f, 16.0f, v), std::memory_order_relaxed); }
float StripChain::getCompressorInputMeter (int s) const noexcept { return juce::isPositiveAndBelow(s,3) ? compIn[s].load() : 0.0f; }
float StripChain::getCompressorOutputMeter (int s) const noexcept { return juce::isPositiveAndBelow(s,3) ? compOut[s].load() : 0.0f; }
float StripChain::getCompressorGRMeter (int s) const noexcept { return juce::isPositiveAndBelow(s,3) ? compGR[s].load() : 0.0f; }

void StripChain::processCompressor (juce::AudioBuffer<float>& b, int slot)
{
    auto& p = compParams[(size_t) slot]; auto& st = compStates[(size_t) slot];
    const int n = b.getNumSamples();
    if (st.dry.getNumSamples() < n) { st.dry.setSize(numChannels, n, false, false, true); st.wet.setSize(numChannels, n, false, false, true); }
    st.dry.makeCopyOf (b, true);
    if (read (p.bypass, 0.0f) > 0.5f) return;

    const auto model = (CompressorModel) juce::jlimit (0, 2, (int) read (p.model, 0));
    const float inDb = read (p.input, 0.0f);
    const float outDb = read (p.output, 0.0f);
    const float attackMs = model == CompressorModel::opticalLA2A ? 10.0f
        : (model == CompressorModel::bluey ? juce::jmax (0.5f, read (p.attack, 5.0f) * 0.72f) : read (p.attack, 5.0f));
    const float releaseMs = model == CompressorModel::opticalLA2A ? 180.0f
        : (model == CompressorModel::bluey ? read (p.release, 100.0f) * 1.25f : read (p.release, 100.0f));
    const float ratio = model == CompressorModel::opticalLA2A
        ? (read (p.mode, 0.0f) > 0.5f ? 10.0f : 3.0f)
        : (read (p.allButtons, 0.0f) > 0.5f ? 12.0f : juce::jlimit (2.0f, 20.0f, read (p.ratio, 4.0f)));
    const float threshold = model == CompressorModel::opticalLA2A ? -18.0f - read (p.peakReduction, 0.0f)
        : (model == CompressorModel::bluey ? -16.0f : -18.0f);
    const float attackC = std::exp (-1.0f / (float (sr) * attackMs * 0.001f));
    const float releaseC = std::exp (-1.0f / (float (sr) * releaseMs * 0.001f));
    const float inputGain = dbToGain (inDb), outputGain = dbToGain (outDb);
    float peakIn = 0.0f, peakOut = 0.0f, maxGR = 0.0f;

    // 스테레오 링크 검출: 좌우 중 큰 레벨을 공통 검출값으로 사용
    for (int i = 0; i < n; ++i)
    {
        float detector = 0.0f;
        for (int ch = 0; ch < numChannels; ++ch) detector = juce::jmax (detector, std::abs (b.getSample (ch, i) * inputGain));
        const float c = detector > st.envelope ? attackC : releaseC;
        st.envelope = c * st.envelope + (1.0f - c) * detector;
        const float levelDb = safeDb (st.envelope);
        const float over = juce::jmax (0.0f, levelDb - threshold);
        float reductionDb = over * (1.0f - 1.0f / ratio);
        if (model == CompressorModel::opticalLA2A) reductionDb *= 0.92f; // 광학식의 완만한 동작을 근사
        if (model == CompressorModel::bluey) reductionDb = std::pow (reductionDb, 0.94f) * 1.04f;
        const float target = dbToGain (-reductionDb);
        const float smoothing = model == CompressorModel::bluey ? 0.28f : 0.35f;
        st.gain = (1.0f - smoothing) * st.gain + smoothing * target;
        maxGR = juce::jmax (maxGR, reductionDb);
        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float x = b.getSample (ch, i);
            peakIn = juce::jmax (peakIn, std::abs (x));
            float y = x * inputGain * st.gain * outputGain;
            b.setSample (ch, i, y); peakOut = juce::jmax (peakOut, std::abs (y));
        }
    }
    st.lastGR = maxGR;
    updateMeter (compIn[slot], peakIn); updateMeter (compOut[slot], peakOut); updateMeter (compGR[slot], maxGR);

    // DELTA는 슬롯 입력과 출력의 차이만 모니터링
    if (read (p.delta, 0.0f) > 0.5f)
        for (int ch = 0; ch < numChannels; ++ch)
            for (int i = 0; i < n; ++i) b.setSample (ch, i, b.getSample (ch, i) - st.dry.getSample (ch, i));
}

void StripChain::updateEQCoefficients()
{
    const auto readEQ = [this] (std::atomic<float>* p, float fallback)
    { return read (p, fallback); };
    const float nyquistSafe = (float) (sr * 0.45);
    const int cutChoice = juce::jlimit (0, 3, (int) readEQ (eqParams.lowCut, 0.0f));
    const float cutHz = cutChoice == 1 ? 60.0f : (cutChoice == 2 ? 80.0f : (cutChoice == 3 ? 120.0f : 20.0f));
    const auto cutCoeffs = juce::dsp::IIR::Coefficients<float>::makeHighPass (sr, cutHz, 0.7071f);
    for (int ch = 0; ch < numChannels; ++ch)
    {
        eqLowCut[(size_t) ch].coefficients = cutCoeffs;
        const auto makeBand = [this, ch] (int band, bool shelfLow, bool shelfHigh, bool air)
        {
            const float f = juce::jlimit (20.0f, (float) (sr * 0.45), read (eqParams.frequency[(size_t) band], band == 0 ? 100.0f : (band == 1 ? 300.0f : (band == 2 ? 1500.0f : (band == 3 ? 8000.0f : 16000.0f)))));
            const float g = juce::jlimit (-18.0f, 18.0f, read (eqParams.gain[(size_t) band], 0.0f));
            const float q = juce::jlimit (0.35f, 2.5f, read (eqParams.q[(size_t) band], 0.7f));
            if (shelfLow) return juce::dsp::IIR::Coefficients<float>::makeLowShelf (sr, f, q, dbToGain (g));
            if (shelfHigh || air) return juce::dsp::IIR::Coefficients<float>::makeHighShelf (sr, f, air ? 0.25f : q, dbToGain (g));
            return juce::dsp::IIR::Coefficients<float>::makePeakFilter (sr, f, q, dbToGain (g));
        };
        eqLow[(size_t) ch].coefficients = makeBand (0, true, false, false);
        eqLowMid[(size_t) ch].coefficients = makeBand (1, false, false, false);
        eqHighMid[(size_t) ch].coefficients = makeBand (2, false, false, false);
        eqHigh[(size_t) ch].coefficients = makeBand (3, false, true, false);
        eqAir[(size_t) ch].coefficients = makeBand (4, false, true, true);
    }
}

void StripChain::processEQ (juce::AudioBuffer<float>& b)
{
    if (read (eqParams.bypass, 0.0f) > 0.5f) return;
    updateEQCoefficients();
    const int channels = juce::jmin (numChannels, b.getNumChannels());
    float inPeak = 0.0f, outPeak = 0.0f;
    for (int ch = 0; ch < channels; ++ch)
    {
        auto* data = b.getWritePointer (ch);
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const float dry = data[i]; inPeak = juce::jmax (inPeak, std::abs (dry));
            float x = dry;
            if ((int) read (eqParams.lowCut, 0.0f) > 0) x = eqLowCut[(size_t) ch].processSample (x);
            x = eqLow[(size_t) ch].processSample (x);
            x = eqLowMid[(size_t) ch].processSample (x);
            x = eqHighMid[(size_t) ch].processSample (x);
            x = eqHigh[(size_t) ch].processSample (x);
            x = eqAir[(size_t) ch].processSample (x);
            data[i] = x; outPeak = juce::jmax (outPeak, std::abs (x));
        }
    }
    updateMeter (eqInputMeter, inPeak); updateMeter (eqOutputMeter, outPeak);
}

void StripChain::process (juce::AudioBuffer<float>& b)
{
    const int n = b.getNumSamples(); const int chs = juce::jmin (numChannels, b.getNumChannels());
    if (chs == 0 || n == 0) return;
    // Tube Preamp: soft saturation 프로토타입
    // 각 단계는 개별 바이패스 파라미터로 확장하도록 분리되어 있습니다.
    // 지금은 안전한 기본 레벨과 연산만 적용합니다.
    for (int slot = 0; slot < compressorCount; ++slot) processCompressor (b, slot);
    processEQ (b);
    const float outGain = read (outputParams.bypass, 0.0f) > 0.5f ? 1.0f : dbToGain (read (outputParams.gain, 0.0f));
    float peak = 0.0f;
    for (int ch = 0; ch < chs; ++ch)
        for (int i = 0; i < n; ++i)
        {
            const float y = b.getSample (ch, i) * outGain;
            b.setSample (ch, i, y); peak = juce::jmax (peak, std::abs (y));
        }
    outputMeter.store (peak, std::memory_order_relaxed);
}
}
