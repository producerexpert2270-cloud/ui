#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "BandModel.h"
#include "EqEngine.h"

//==============================================================================
// Rdeq - equalizador dinamico (etapa 3: bandas adicionaveis e removiveis)
//==============================================================================
class RdeqAudioProcessor : public juce::AudioProcessor
{
public:
    RdeqAudioProcessor();
    ~RdeqAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Parametros do plug-in (por enquanto, so o ganho de saida)
    juce::AudioProcessorValueTreeState apvts;

    // Escala vertical do grafico (6, 12, 18 ou 24 dB)
    std::atomic<int> displayRangeDb { 18 };

    // Bandas do equalizador (a interface escreve aqui e o audio le daqui)
    eq::BandModel& getBandModel() { return bandModel; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    eq::BandModel bandModel;          // capacidade padrao: 64 bandas
    eq::EqEngine engine { bandModel };

    std::atomic<float>* pOutGain = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RdeqAudioProcessor)
};
