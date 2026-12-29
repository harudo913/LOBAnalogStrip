#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class LOBAnalogStripAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit LOBAnalogStripAudioProcessorEditor (LOBAnalogStripAudioProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAttachment  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    void styleSlider (juce::Slider&, const juce::String& suffix = {});
    void styleButton (juce::ToggleButton&);
    void styleCombo (juce::ComboBox&);
    void addSlider (juce::Slider&, const juce::String& id, const juce::String& label,
                    std::vector<std::unique_ptr<SliderAttachment>>&);
    void addButton (juce::ToggleButton&, const juce::String& id,
                    std::vector<std::unique_ptr<ButtonAttachment>>&);
    void addCombo (juce::ComboBox&, const juce::String& id, const juce::StringArray& choices,
                   std::vector<std::unique_ptr<ComboAttachment>>&);
    void drawModule (juce::Graphics&, juce::Rectangle<int>, const juce::String&, bool enabled) const;

    LOBAnalogStripAudioProcessor& audioProcessor;
    juce::Label title, subtitle, footer;

    juce::ToggleButton preBypass { "BYPASS" };
    juce::Slider preGain;
    juce::Label preGainLabel;

    std::array<juce::ToggleButton, 3> compBypass;
    std::array<juce::ComboBox, 3> compModel, compMeter;
    std::array<std::array<juce::Slider, 6>, 3> compKnobs;
    std::array<std::array<juce::Label, 6>, 3> compLabels;
    std::array<juce::ToggleButton, 3> compMode, compAll, compDelta;

    juce::ToggleButton eqBypass { "BYPASS" }, eqDelta { "DELTA" };
    juce::ComboBox eqModel, eqLowCut, eqSlope;
    std::array<std::array<juce::Slider, 3>, 5> eqKnobs;
    std::array<std::array<juce::Label, 3>, 5> eqLabels;

    juce::ToggleButton driveBypass { "BYPASS" };
    juce::Slider driveAmount;
    juce::Label driveLabel;
    juce::ToggleButton outBypass { "BYPASS" };
    juce::Slider outGain;
    juce::Label outLabel;

    std::vector<std::unique_ptr<SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<ButtonAttachment>> buttonAttachments;
    std::vector<std::unique_ptr<ComboAttachment>> comboAttachments;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LOBAnalogStripAudioProcessorEditor)
};
