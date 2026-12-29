#pragma once
#include <JuceHeader.h>
#include <array>

// LOB ANALOG STRIP - DSP 기본 구조
// 이 버전의 컴프레서들은 회로 동작을 참고한 자체 알고리즘 프로토타입이며
// 실제 하드웨어 회로를 완벽히 복각한 모델은 아닙니다.

namespace lob
{
enum class CompressorModel : int { fet1176 = 0, opticalLA2A = 1, bluey = 2 };
enum class MeterMode : int { input = 0, output = 1, gainReduction = 2 };
enum class Module : int { preamp = 0, comp1, comp2, comp3, eq, drive, output, count };

struct CompressorParams
{
    std::atomic<float>* bypass = nullptr;
    std::atomic<float>* model = nullptr;
    std::atomic<float>* input = nullptr;
    std::atomic<float>* output = nullptr;
    std::atomic<float>* attack = nullptr;
    std::atomic<float>* release = nullptr;
    std::atomic<float>* ratio = nullptr;
    std::atomic<float>* peakReduction = nullptr;
    std::atomic<float>* mode = nullptr;
    std::atomic<float>* allButtons = nullptr;
    std::atomic<float>* delta = nullptr;
    std::atomic<float>* meterMode = nullptr;
};

class StripChain
{
public:
    static constexpr int compressorCount = 3;
    void prepare (double sampleRate, int maxBlockSize, int channels);
    void reset();
    void process (juce::AudioBuffer<float>& buffer);
    void setCompressorParams (int slot, const CompressorParams& params);

    // UI 미터가 읽는 선형 진폭/GR 값 (스레드 간 안전한 atomic)
    float getCompressorInputMeter (int slot) const noexcept;
    float getCompressorOutputMeter (int slot) const noexcept;
    float getCompressorGRMeter (int slot) const noexcept;
    float getOutputMeter() const noexcept { return outputMeter.load(); }

private:
    struct CompressorState
    {
        float envelope = 0.0f;
        float gain = 1.0f;
        float lastGR = 0.0f;
        juce::AudioBuffer<float> dry;
        juce::AudioBuffer<float> wet;
    };

    void processCompressor (juce::AudioBuffer<float>&, int slot);
    void processEQ (juce::AudioBuffer<float>&);
    float read (std::atomic<float>* p, float fallback) const noexcept;
    void updateMeter (std::atomic<float>& target, float value) noexcept;

    double sr = 44100.0;
    int numChannels = 2;
    std::array<CompressorParams, compressorCount> compParams {};
    std::array<CompressorState, compressorCount> compStates {};

    juce::dsp::IIR::Filter<float> lowCutL, lowCutR;
    juce::dsp::IIR::Filter<float> lowShelfL, lowShelfR;
    juce::dsp::IIR::Filter<float> lowMidL, lowMidR;
    juce::dsp::IIR::Filter<float> highMidL, highMidR;
    juce::dsp::IIR::Filter<float> highShelfL, highShelfR;
    juce::dsp::IIR::Filter<float> airL, airR;
    juce::dsp::IIR::Filter<float> driveToneL, driveToneR;

    std::atomic<float> compIn[compressorCount] {}, compOut[compressorCount] {}, compGR[compressorCount] {};
    std::atomic<float> outputMeter { 0.0f };
    juce::AudioBuffer<float> stageDry, stageWet;
};
}
