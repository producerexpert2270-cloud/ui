#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
RdeqAudioProcessor::RdeqAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    pOutGain = apvts.getRawParameterValue ("out_gain");
}

juce::AudioProcessorValueTreeState::ParameterLayout RdeqAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "out_gain", 1 }, "Output Gain",
        juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    return layout;
}

//==============================================================================
void RdeqAudioProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate, pOutGain->load());
}

bool RdeqAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainOutputChannelSet() == layouts.getMainInputChannelSet();
}

void RdeqAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = juce::jmin (2, getTotalNumInputChannels(), buffer.getNumChannels());
    const int numSamples  = buffer.getNumSamples();

    if (numChannels <= 0 || numSamples <= 0)
        return;

    engine.setOutputGainDb (pOutGain->load());

    engine.process (buffer.getWritePointer (0),
                    numChannels > 1 ? buffer.getWritePointer (1) : nullptr,
                    numSamples);
}

//==============================================================================
juce::AudioProcessorEditor* RdeqAudioProcessor::createEditor()
{
    return new RdeqAudioProcessorEditor (*this);
}

void RdeqAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::XmlElement root ("RdeqState");
    root.setAttribute ("version", 2);
    root.setAttribute ("range", displayRangeDb.load());
    root.setAttribute ("nextId", bandModel.getNextId());

    if (auto params = apvts.copyState().createXml())
        root.addChildElement (params.release());

    auto* bands = root.createNewChildElement ("Bands");

    for (const auto& b : bandModel.getSnapshot())
    {
        auto* e = bands->createNewChildElement ("Band");
        e->setAttribute ("id", b.id);
        e->setAttribute ("type", b.type);
        e->setAttribute ("enabled", b.enabled ? 1 : 0);
        e->setAttribute ("selected", b.selected ? 1 : 0);
        e->setAttribute ("freq", (double) b.freq);
        e->setAttribute ("gain", (double) b.gain);
        e->setAttribute ("q", (double) b.q);
        e->setAttribute ("colour", juce::String::toHexString ((int) b.colour));
    }

    copyXmlToBinary (root, destData);
}

void RdeqAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);

    if (xml == nullptr || ! xml->hasTagName ("RdeqState"))
        return;

    if (auto* params = xml->getChildByName (apvts.state.getType().toString()))
        apvts.replaceState (juce::ValueTree::fromXml (*params));

    displayRangeDb = xml->getIntAttribute ("range", 18);

    std::vector<eq::BandInfo> list;

    if (auto* bands = xml->getChildByName ("Bands"))
    {
        for (auto* e : bands->getChildIterator())
        {
            eq::BandInfo b;
            b.id       = e->getIntAttribute ("id", 0);
            b.type     = e->getIntAttribute ("type", eq::Bell);
            b.enabled  = e->getIntAttribute ("enabled", 1) != 0;
            b.selected = e->getIntAttribute ("selected", 0) != 0;
            b.freq     = (float) e->getDoubleAttribute ("freq", 1000.0);
            b.gain     = (float) e->getDoubleAttribute ("gain", 0.0);
            b.q        = (float) e->getDoubleAttribute ("q", 1.0);
            b.colour   = (std::uint32_t) e->getStringAttribute ("colour", "ff2ee66b").getHexValue32();
            list.push_back (b);
        }
    }

    bandModel.restore (list, xml->getIntAttribute ("nextId", 1));
}

//==============================================================================
// Funcao que o JUCE usa para criar o plug-in
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new RdeqAudioProcessor();
}
