#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class LOBAnalogStripAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit LOBAnalogStripAudioProcessorEditor (LOBAnalogStripAudioProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override { repaint(); }
    LOBAnalogStripAudioProcessor& processor;
    juce::Label title;
    juce::Label status;
    std::array<juce::Label, 7> modules;
    std::array<juce::Label, 4> meterLabels;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LOBAnalogStripAudioProcessorEditor)
};
