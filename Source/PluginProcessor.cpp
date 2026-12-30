#include "PluginProcessor.h"
#include "PluginEditor.h"

static juce::String compPrefix (int i) { return "C" + juce::String (i + 1) + "_"; }

juce::AudioProcessorValueTreeState::ParameterLayout LOBAnalogStripAudioProcessor::createParameters()
{
    using APF = juce::AudioParameterFloat; using APB = juce::AudioParameterBool; using APC = juce::AudioParameterChoice;
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    p.add (std::make_unique<APF> ("PRE_GAIN", "Preamp Gain", juce::NormalisableRange<float> (0.0f, 24.0f, 0.5f), 0.0f));
    p.add (std::make_unique<APB> ("PRE_BYPASS", "Preamp Bypass", false));
    for (int i = 0; i < 3; ++i)
    {
        const auto x = compPrefix(i);
        p.add (std::make_unique<APB> (x + "BYPASS", "Compressor Bypass", false));
        p.add (std::make_unique<APC> (x + "MODEL", "Compressor Model", juce::StringArray { "1176 FET", "LA-2A Optical", "Bluey" }, 0));
        p.add (std::make_unique<APF> (x + "INPUT", "Input", -24.0f, 24.0f, 0.0f));
        p.add (std::make_unique<APF> (x + "OUTPUT", "Output", -24.0f, 24.0f, 0.0f));
        p.add (std::make_unique<APF> (x + "ATTACK", "Attack", 0.1f, 100.0f, 5.0f));
        p.add (std::make_unique<APF> (x + "RELEASE", "Release", 5.0f, 1200.0f, 100.0f));
        p.add (std::make_unique<APF> (x + "RATIO", "Ratio", 2.0f, 20.0f, 4.0f));
        p.add (std::make_unique<APF> (x + "PEAK", "Peak Reduction", 0.0f, 40.0f, 0.0f));
        p.add (std::make_unique<APB> (x + "LIMIT", "Compress / Limit", false));
        p.add (std::make_unique<APB> (x + "ALL", "All Buttons In", false));
        p.add (std::make_unique<APB> (x + "DELTA", "Compressor Delta", false));
        p.add (std::make_unique<APC> (x + "METER", "Meter Mode", juce::StringArray { "IN", "OUT", "GR" }, 2));
    }
    p.add (std::make_unique<APB> ("EQ_BYPASS", "EQ Bypass", false));
    p.add (std::make_unique<APC> ("EQ_MODEL", "Neve Model", juce::StringArray { "1073", "1084" }, 0));
    p.add (std::make_unique<APC> ("EQ_LOWCUT", "Low Cut", juce::StringArray { "OFF", "60 Hz", "80 Hz", "120 Hz" }, 0));
    p.add (std::make_unique<APC> ("EQ_LCSLOPE", "Low Cut Slope", juce::StringArray { "12 dB", "18 dB", "24 dB" }, 1));
    const juce::StringArray bands { "LOW", "LMID", "HMID", "HIGH", "AIR40K" };
    const std::array<float, 5> defaults { 100.0f, 300.0f, 1500.0f, 8000.0f, 16000.0f };
    for (int i = 0; i < bands.size(); ++i)
    {
        const auto band = bands[i];
        p.add (std::make_unique<APF> ("EQ_" + band + "_FREQ", band + " Frequency", juce::NormalisableRange<float> (20.0f, 20000.0f, 1.0f, 0.35f), defaults[(size_t) i]));
        p.add (std::make_unique<APF> ("EQ_" + band + "_GAIN", band + " Gain", juce::NormalisableRange<float> (-18.0f, 18.0f, 0.5f), 0.0f));
        p.add (std::make_unique<APF> ("EQ_" + band + "_Q", band + " Q", juce::NormalisableRange<float> (0.35f, 2.5f, 0.05f), i == 4 ? 0.25f : 0.7f));
    }
    p.add (std::make_unique<APB> ("EQ_DELTA", "EQ Delta", false));
    p.add (std::make_unique<APB> ("OUT_BYPASS", "Output Bypass", false));
    p.add (std::make_unique<APF> ("OUT_GAIN", "Output Gain", -24.0f, 12.0f, 0.0f));
    return p;
}

LOBAnalogStripAudioProcessor::LOBAnalogStripAudioProcessor()
: AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
  parameters (*this, nullptr, "LOB_STATE", createParameters())
{
    for (int i = 0; i < 3; ++i)
    {
        const auto x = compPrefix(i);
        lob::CompressorParams cp;
        cp.bypass = parameters.getRawParameterValue (x + "BYPASS"); cp.model = parameters.getRawParameterValue (x + "MODEL");
        cp.input = parameters.getRawParameterValue (x + "INPUT"); cp.output = parameters.getRawParameterValue (x + "OUTPUT");
        cp.attack = parameters.getRawParameterValue (x + "ATTACK"); cp.release = parameters.getRawParameterValue (x + "RELEASE");
        cp.ratio = parameters.getRawParameterValue (x + "RATIO"); cp.peakReduction = parameters.getRawParameterValue (x + "PEAK");
        cp.mode = parameters.getRawParameterValue (x + "LIMIT"); cp.allButtons = parameters.getRawParameterValue (x + "ALL");
        cp.delta = parameters.getRawParameterValue (x + "DELTA"); cp.meterMode = parameters.getRawParameterValue (x + "METER");
        strip.setCompressorParams (i, cp);
    }
    lob::EQParams eq;
    eq.bypass = parameters.getRawParameterValue ("EQ_BYPASS");
    eq.lowCut = parameters.getRawParameterValue ("EQ_LOWCUT");
    eq.lowCutSlope = parameters.getRawParameterValue ("EQ_LCSLOPE");
    const juce::StringArray eqBands { "LOW", "LMID", "HMID", "HIGH", "AIR40K" };
    for (int i = 0; i < eqBands.size(); ++i)
    {
        eq.frequency[(size_t) i] = parameters.getRawParameterValue ("EQ_" + eqBands[i] + "_FREQ");
        eq.gain[(size_t) i] = parameters.getRawParameterValue ("EQ_" + eqBands[i] + "_GAIN");
        eq.q[(size_t) i] = parameters.getRawParameterValue ("EQ_" + eqBands[i] + "_Q");
    }
    strip.setEQParams (eq);
    lob::OutputParams out;
    out.bypass = parameters.getRawParameterValue ("OUT_BYPASS");
    out.gain = parameters.getRawParameterValue ("OUT_GAIN");
    strip.setOutputParams (out);
}
void LOBAnalogStripAudioProcessor::prepareToPlay (double sr, int block) { strip.prepare (sr, block, getTotalNumOutputChannels()); }
void LOBAnalogStripAudioProcessor::releaseResources() { strip.reset(); }
bool LOBAnalogStripAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{ return l.getMainInputChannelSet() == l.getMainOutputChannelSet() && (l.getMainOutputChannelSet() == juce::AudioChannelSet::mono() || l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()); }
void LOBAnalogStripAudioProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch) b.clear (ch, 0, b.getNumSamples());
    strip.process (b);
}
juce::AudioProcessorEditor* LOBAnalogStripAudioProcessor::createEditor() { return new LOBAnalogStripAudioProcessorEditor (*this); }
void LOBAnalogStripAudioProcessor::getStateInformation (juce::MemoryBlock& d) { auto s = parameters.copyState(); std::unique_ptr<juce::XmlElement> xml (s.createXml()); copyXmlToBinary (*xml, d); }
void LOBAnalogStripAudioProcessor::setStateInformation (const void* data, int size)
{ std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, size)); if (xml && xml->hasTagName (parameters.state.getType())) parameters.replaceState (juce::ValueTree::fromXml (*xml)); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LOBAnalogStripAudioProcessor(); }
