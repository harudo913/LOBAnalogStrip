#include "PluginEditor.h"

LOBAnalogStripAudioProcessorEditor::LOBAnalogStripAudioProcessorEditor (LOBAnalogStripAudioProcessor& p)
: AudioProcessorEditor (&p), processor (p)
{
    setSize (760, 900);
    title.setText ("LOB  /  ANALOG STRIP", juce::dontSendNotification);
    title.setFont (juce::Font (juce::FontOptions (27.0f, juce::Font::bold)));
    title.setColour (juce::Label::textColourId, juce::Colours::whitesmoke);
    addAndMakeVisible (title);
    status.setText ("ANALOG CHANNEL PROCESSOR     •     BUILD 0.1", juce::dontSendNotification);
    status.setColour (juce::Label::textColourId, juce::Colours::silver);
    addAndMakeVisible (status);
    const juce::StringArray names { "01  TUBE PREAMP", "02  COMPRESSOR 1  /  1176 · LA-2A · BLUEY", "03  COMPRESSOR 2  /  1176 · LA-2A · BLUEY", "04  COMPRESSOR 3  /  1176 · LA-2A · BLUEY", "05  ANALOG EQ  /  NEVE · AIR 40K", "06  ANALOG DRIVE", "07  OUTPUT" };
    for (int i = 0; i < 7; ++i)
    {
        modules[(size_t)i].setText (names[i], juce::dontSendNotification);
        modules[(size_t)i].setColour (juce::Label::textColourId, juce::Colours::white);
        modules[(size_t)i].setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)));
        addAndMakeVisible (modules[(size_t)i]);
    }
    startTimerHz (15);
}
void LOBAnalogStripAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff111315));
    g.setColour (juce::Colour (0xff292d30));
    g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (12.0f), 8.0f);
    g.setColour (juce::Colour (0xff090a0b));
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (12.0f), 8.0f, 1.0f);
    for (int i = 0; i < 7; ++i)
    {
        auto r = juce::Rectangle<float> (28.0f, 100.0f + i * 103.0f, getWidth() - 56.0f, 91.0f);
        g.setColour (juce::Colour (0xff1b1e20)); g.fillRoundedRectangle (r, 4.0f);
        g.setColour (juce::Colour (0xff51575a)); g.drawRoundedRectangle (r, 4.0f, 1.0f);
        g.setColour (juce::Colour (0xff343a3d)); g.drawHorizontalLine ((int) r.getY() + 30, r.getX() + 10, r.getRight() - 10);
    }
    g.setColour (juce::Colour (0xffb5b9ba));
    g.setFont (11.0f);
    g.drawText ("DSP CORE PROTOTYPE  |  UI / CONTROL BINDINGS IN PROGRESS", 30, getHeight() - 35, getWidth() - 60, 18, juce::Justification::centredLeft);
}
void LOBAnalogStripAudioProcessorEditor::resized()
{
    title.setBounds (30, 25, getWidth() - 60, 38);
    status.setBounds (32, 63, getWidth() - 64, 20);
    for (int i = 0; i < 7; ++i) modules[(size_t)i].setBounds (44, 108 + i * 103, getWidth() - 88, 25);
}
