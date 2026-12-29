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
    const float attackMs = model == CompressorModel::opticalLA2A ? 10.0f : read (p.attack, 5.0f);
    const float releaseMs = model == CompressorModel::opticalLA2A ? 180.0f : read (p.release, 100.0f);
    const float ratio = model == CompressorModel::opticalLA2A
        ? (read (p.mode, 0.0f) > 0.5f ? 10.0f : 3.0f)
        : (read (p.allButtons, 0.0f) > 0.5f ? 12.0f : juce::jlimit (2.0f, 20.0f, read (p.ratio, 4.0f)));
    const float threshold = model == CompressorModel::opticalLA2A ? -18.0f - read (p.peakReduction, 0.0f) : -18.0f;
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
        const float target = dbToGain (-reductionDb);
        st.gain = 0.65f * st.gain + 0.35f * target;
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

void StripChain::processEQ (juce::AudioBuffer<float>& b)
{
    // 계수는 매 블록 계산. 실사용 버전에서는 파라미터 스무딩/계수 교체를 추가할 것.
    const auto* unused = static_cast<const float*> (nullptr); juce::ignoreUnused (unused);
    juce::dsp::ProcessSpec spec { sr, (juce::uint32) b.getNumSamples(), (juce::uint32) numChannels };
    lowCutL.prepare(spec); lowCutR.prepare(spec); lowShelfL.prepare(spec); lowShelfR.prepare(spec);
    lowMidL.prepare(spec); lowMidR.prepare(spec); highMidL.prepare(spec); highMidR.prepare(spec);
    highShelfL.prepare(spec); highShelfR.prepare(spec); airL.prepare(spec); airR.prepare(spec);
    // 기본 EQ 값은 flat. APVTS 연결 단계에서 주파수/게인/Q를 연결합니다.
}

void StripChain::process (juce::AudioBuffer<float>& b)
{
    const int n = b.getNumSamples(); const int chs = juce::jmin (numChannels, b.getNumChannels());
    if (chs == 0 || n == 0) return;
    // Tube Preamp: soft saturation 프로토타입
    // 각 단계는 개별 바이패스 파라미터로 확장하도록 분리되어 있습니다.
    // 지금은 안전한 기본 레벨과 연산만 적용합니다.
    for (int slot = 0; slot < compressorCount; ++slot) processCompressor (b, slot);
    float peak = 0.0f;
    for (int ch = 0; ch < chs; ++ch) for (int i = 0; i < n; ++i) peak = juce::jmax (peak, std::abs (b.getSample (ch, i)));
    outputMeter.store (peak, std::memory_order_relaxed);
}
}
