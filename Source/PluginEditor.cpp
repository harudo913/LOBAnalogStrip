#include "PluginEditor.h"

namespace
{
const juce::Colour panel (0xff1b1e20), edge (0xff50575a), text (0xffe7e9e9), muted (0xffa7adaf);
const juce::StringArray compNames { "1176 FET", "LA-2A OPTICAL", "BLUEY" };
const juce::StringArray meterNames { "IN", "OUT", "GR" };

juce::String compId (int slot, const juce::String& suffix)
{
    return "C" + juce::String (slot + 1) + "_" + suffix;
}
}

LOBAnalogStripAudioProcessorEditor::LOBAnalogStripAudioProcessorEditor (LOBAnalogStripAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (1040, 1160);
    setResizable (true, true);
    setResizeLimits (820, 900, 1500, 1500);

    title.setText ("LOB  /  ANALOG STRIP", juce::dontSendNotification);
    title.setFont (juce::Font (juce::FontOptions (27.0f, juce::Font::bold)));
    title.setColour (juce::Label::textColourId, text);
    addAndMakeVisible (title);
    subtitle.setText ("ANALOG CHANNEL PROCESSOR     •     BUILD 0.2", juce::dontSendNotification);
    subtitle.setFont (juce::Font (juce::FontOptions (11.0f)));
    subtitle.setColour (juce::Label::textColourId, muted);
    addAndMakeVisible (subtitle);
    footer.setText ("LOB SOUND  /  CONTROL SURFACE 0.2  /  DSP DEVELOPMENT IN PROGRESS", juce::dontSendNotification);
    footer.setFont (juce::Font (juce::FontOptions (10.0f)));
    footer.setColour (juce::Label::textColourId, muted);
    addAndMakeVisible (footer);

    styleButton (preBypass); addAndMakeVisible (preBypass);
    styleSlider (preGain, " dB"); addAndMakeVisible (preGain);
    preGainLabel.setText ("GAIN", juce::dontSendNotification); addAndMakeVisible (preGainLabel);
    addSlider (preGain, "PRE_GAIN", "GAIN", sliderAttachments);
    addButton (preBypass, "PRE_BYPASS", buttonAttachments);

    for (int s = 0; s < 3; ++s)
    {
        styleButton (compBypass[(size_t) s]); addAndMakeVisible (compBypass[(size_t) s]);
        styleCombo (compModel[(size_t) s]); addAndMakeVisible (compModel[(size_t) s]);
        styleCombo (compMeter[(size_t) s]); addAndMakeVisible (compMeter[(size_t) s]);
        addCombo (compModel[(size_t) s], compId (s, "MODEL"), compNames, comboAttachments);
        addCombo (compMeter[(size_t) s], compId (s, "METER"), meterNames, comboAttachments);
        addButton (compBypass[(size_t) s], compId (s, "BYPASS"), buttonAttachments);

        const juce::StringArray names { "INPUT", "OUTPUT", "ATTACK", "RELEASE", "RATIO", "PEAK" };
        const juce::StringArray suffixes { "INPUT", "OUTPUT", "ATTACK", "RELEASE", "RATIO", "PEAK" };
        for (int k = 0; k < 6; ++k)
        {
            auto& slider = compKnobs[(size_t) s][(size_t) k];
            styleSlider (slider, k < 2 ? " dB" : (k == 2 || k == 3 ? " ms" : (k == 4 ? ":1" : " dB")));
            addAndMakeVisible (slider);
            compLabels[(size_t) s][(size_t) k].setText (names[k], juce::dontSendNotification);
            compLabels[(size_t) s][(size_t) k].setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
            compLabels[(size_t) s][(size_t) k].setColour (juce::Label::textColourId, muted);
            compLabels[(size_t) s][(size_t) k].setJustificationType (juce::Justification::centred);
            addAndMakeVisible (compLabels[(size_t) s][(size_t) k]);
            addSlider (slider, compId (s, suffixes[k]), names[k], sliderAttachments);
        }
        styleButton (compMode[(size_t) s]); compMode[(size_t) s].setButtonText ("LIMIT"); addAndMakeVisible (compMode[(size_t) s]);
        styleButton (compAll[(size_t) s]); compAll[(size_t) s].setButtonText ("ALL IN"); addAndMakeVisible (compAll[(size_t) s]);
        styleButton (compDelta[(size_t) s]); compDelta[(size_t) s].setButtonText ("DELTA"); addAndMakeVisible (compDelta[(size_t) s]);
        addButton (compMode[(size_t) s], compId (s, "LIMIT"), buttonAttachments);
        addButton (compAll[(size_t) s], compId (s, "ALL"), buttonAttachments);
        addButton (compDelta[(size_t) s], compId (s, "DELTA"), buttonAttachments);
    }

    styleButton (eqBypass); addAndMakeVisible (eqBypass);
    styleButton (eqDelta); addAndMakeVisible (eqDelta);
    styleCombo (eqModel); styleCombo (eqLowCut); styleCombo (eqSlope);
    eqModel.addItemList ({ "1073", "1084" }, 1);
    eqLowCut.addItemList ({ "LOW CUT OFF", "60 Hz", "80 Hz", "120 Hz" }, 1);
    eqSlope.addItemList ({ "12 dB", "18 dB", "24 dB" }, 1);
    addAndMakeVisible (eqModel); addAndMakeVisible (eqLowCut); addAndMakeVisible (eqSlope);
    addCombo (eqModel, "EQ_MODEL", { "1073", "1084" }, comboAttachments);
    addCombo (eqLowCut, "EQ_LOWCUT", { "OFF", "60 Hz", "80 Hz", "120 Hz" }, comboAttachments);
    addCombo (eqSlope, "EQ_LCSLOPE", { "12 dB", "18 dB", "24 dB" }, comboAttachments);
    addButton (eqBypass, "EQ_BYPASS", buttonAttachments);
    addButton (eqDelta, "EQ_DELTA", buttonAttachments);

    const juce::StringArray bands { "LOW", "LOW MID", "HIGH MID", "HIGH", "AIR 40K" };
    const juce::StringArray ids { "LOW", "LMID", "HMID", "HIGH", "AIR40K" };
    for (int b = 0; b < 5; ++b)
    {
        const juce::StringArray types { "FREQ", "GAIN", "Q" };
        for (int k = 0; k < 3; ++k)
        {
            auto& slider = eqKnobs[(size_t) b][(size_t) k];
            styleSlider (slider, k == 0 ? " Hz" : (k == 1 ? " dB" : ""));
            addAndMakeVisible (slider);
            eqLabels[(size_t) b][(size_t) k].setText (k == 0 ? bands[b] : (k == 1 ? "GAIN" : "Q"), juce::dontSendNotification);
            eqLabels[(size_t) b][(size_t) k].setFont (juce::Font (juce::FontOptions (9.0f, juce::Font::bold)));
            eqLabels[(size_t) b][(size_t) k].setColour (juce::Label::textColourId, muted);
            eqLabels[(size_t) b][(size_t) k].setJustificationType (juce::Justification::centred);
            addAndMakeVisible (eqLabels[(size_t) b][(size_t) k]);
            addSlider (slider, "EQ_" + ids[b] + "_" + types[k], types[k], sliderAttachments);
        }
    }

    styleButton (driveBypass); addAndMakeVisible (driveBypass);
    styleSlider (driveAmount, " %"); addAndMakeVisible (driveAmount);
    driveLabel.setText ("DRIVE", juce::dontSendNotification); addAndMakeVisible (driveLabel);
    addButton (driveBypass, "DRIVE_BYPASS", buttonAttachments);
    addSlider (driveAmount, "DRIVE_AMOUNT", "DRIVE", sliderAttachments);

    styleButton (outBypass); addAndMakeVisible (outBypass);
    styleSlider (outGain, " dB"); addAndMakeVisible (outGain);
    outLabel.setText ("OUTPUT GAIN", juce::dontSendNotification); addAndMakeVisible (outLabel);
    addButton (outBypass, "OUT_BYPASS", buttonAttachments);
    addSlider (outGain, "OUT_GAIN", "OUTPUT", sliderAttachments);
}

void LOBAnalogStripAudioProcessorEditor::styleSlider (juce::Slider& s, const juce::String& suffix)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 76, 18);
    s.setTextValueSuffix (suffix);
    s.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffc1c5c6));
    s.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff555c60));
    s.setColour (juce::Slider::thumbColourId, juce::Colour (0xffeeeeee));
    s.setColour (juce::Slider::textBoxTextColourId, text);
    s.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff111416));
    s.setColour (juce::Slider::textBoxOutlineColourId, edge);
}
void LOBAnalogStripAudioProcessorEditor::styleButton (juce::ToggleButton& b)
{
    b.setColour (juce::ToggleButton::textColourId, text);
    b.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xffd6d9da));
    b.setColour (juce::ToggleButton::tickDisabledColourId, muted);
}
void LOBAnalogStripAudioProcessorEditor::styleCombo (juce::ComboBox& c)
{
    c.setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff101315));
    c.setColour (juce::ComboBox::textColourId, text);
    c.setColour (juce::ComboBox::outlineColourId, edge);
    c.setColour (juce::ComboBox::arrowColourId, muted);
}
void LOBAnalogStripAudioProcessorEditor::addSlider (juce::Slider& s, const juce::String& id, const juce::String&, std::vector<std::unique_ptr<SliderAttachment>>& a)
{ a.push_back (std::make_unique<SliderAttachment> (audioProcessor.parameters, id, s)); }
void LOBAnalogStripAudioProcessorEditor::addButton (juce::ToggleButton& b, const juce::String& id, std::vector<std::unique_ptr<ButtonAttachment>>& a)
{ a.push_back (std::make_unique<ButtonAttachment> (audioProcessor.parameters, id, b)); }
void LOBAnalogStripAudioProcessorEditor::addCombo (juce::ComboBox& c, const juce::String& id, const juce::StringArray& choices, std::vector<std::unique_ptr<ComboAttachment>>& a)
{
    if (c.getNumItems() == 0) c.addItemList (choices, 1);
    a.push_back (std::make_unique<ComboAttachment> (audioProcessor.parameters, id, c));
}
void LOBAnalogStripAudioProcessorEditor::drawModule (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& name, bool enabled) const
{
    g.setColour (panel); g.fillRoundedRectangle (r.toFloat(), 5.0f);
    g.setColour (edge); g.drawRoundedRectangle (r.toFloat(), 5.0f, 1.0f);
    g.setColour (text); g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    g.drawText (name, r.withTrimmedLeft (18).withHeight (25), juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xff3a4043)); g.drawHorizontalLine (r.getY() + 30, (float) r.getX() + 12.0f, (float) r.getRight() - 12.0f);
}
void LOBAnalogStripAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff101214));
    g.setColour (juce::Colour (0xff292d30)); g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (10.0f), 8.0f);
    g.setColour (juce::Colour (0xff090a0b)); g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (10.0f), 8.0f, 1.0f);
    const int x = 22, w = getWidth() - 44;
    int y = 96;
    drawModule (g, { x, y, w, 112 }, "01   TUBE PREAMP", true); y += 120;
    for (int i = 0; i < 3; ++i) { drawModule (g, { x, y, w, 142 }, "0" + juce::String (i + 2) + "   COMPRESSOR " + juce::String (i + 1), true); y += 150; }
    drawModule (g, { x, y, w, 190 }, "05   ANALOG EQ  /  NEVE STYLE", true); y += 198;
    drawModule (g, { x, y, w, 112 }, "06   ANALOG DRIVE", true); y += 120;
    drawModule (g, { x, y, w, 112 }, "07   OUTPUT", true);
}
void LOBAnalogStripAudioProcessorEditor::resized()
{
    const int w = getWidth();
    title.setBounds (26, 18, w - 52, 36); subtitle.setBounds (28, 55, w - 56, 20);
    int y = 96; const int right = w - 48;
    preBypass.setBounds (right - 100, y + 42, 88, 26);
    preGain.setBounds (145, y + 34, 115, 72); preGainLabel.setBounds (145, y + 30, 115, 14); y += 120;

    for (int s = 0; s < 3; ++s)
    {
        compBypass[(size_t) s].setBounds (right - 95, y + 5, 85, 24);
        compModel[(size_t) s].setBounds (145, y + 5, 145, 25);
        compMeter[(size_t) s].setBounds (right - 190, y + 5, 85, 25);
        const int startX = 145, gap = juce::jmax (105, (w - 330) / 6);
        for (int k = 0; k < 6; ++k)
        {
            const int xx = startX + k * gap;
            compLabels[(size_t) s][(size_t) k].setBounds (xx, y + 37, 82, 14);
            compKnobs[(size_t) s][(size_t) k].setBounds (xx, y + 47, 82, 86);
        }
        compMode[(size_t) s].setBounds (310, y + 5, 66, 24);
        compAll[(size_t) s].setBounds (382, y + 5, 72, 24);
        compDelta[(size_t) s].setBounds (460, y + 5, 76, 24);
        y += 150;
    }
    eqBypass.setBounds (right - 95, y + 4, 85, 24);
    eqModel.setBounds (145, y + 4, 100, 25); eqLowCut.setBounds (255, y + 4, 125, 25); eqSlope.setBounds (390, y + 4, 85, 25);
    eqDelta.setBounds (right - 190, y + 4, 85, 24);
    const int bandWidth = (w - 190) / 5;
    for (int b = 0; b < 5; ++b)
    {
        const int bx = 100 + b * bandWidth;
        for (int k = 0; k < 3; ++k)
        {
            eqLabels[(size_t) b][(size_t) k].setBounds (bx + k * 2, y + 42, bandWidth / 3, 14);
            eqKnobs[(size_t) b][(size_t) k].setBounds (bx + k * (bandWidth / 3), y + 55, bandWidth / 3, 90);
        }
    }
    y += 198;
    driveBypass.setBounds (right - 100, y + 42, 88, 26); driveLabel.setBounds (145, y + 30, 120, 14); driveAmount.setBounds (145, y + 43, 120, 65); y += 120;
    outBypass.setBounds (right - 100, y + 42, 88, 26); outLabel.setBounds (145, y + 30, 120, 14); outGain.setBounds (145, y + 43, 120, 65);
    footer.setBounds (24, getHeight() - 28, w - 48, 16);
}
