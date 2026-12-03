#pragma once

#include <complex>
#include <functional>

#include "PluginProcessor.h"

//==============================================================================
// Visual do Rdeq: fundo escuro, detalhes verdes e botoes brancos
//==============================================================================
class RdeqLookAndFeel : public juce::LookAndFeel_V4
{
public:
    RdeqLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;

    void drawToggleButton (juce::Graphics&, juce::ToggleButton&,
                           bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
};

// Escolhe uma frequencia livre para uma banda nova (no maior vao entre as bandas existentes)
float findFreeFrequency (const eq::BandModel& model);

//==============================================================================
// Grafico: grade, curvas, nos (bandas) e todas as interacoes com o mouse
//   - duplo clique no vazio: cria banda      - clique no no: seleciona
//   - arrastar o no: frequencia e ganho      - roda do mouse sobre o no: Q
//   - duplo clique no no: ativa/desativa     - Delete: exclui a banda selecionada
//   - botao direito: menu (tipo, ativar, excluir, adicionar)
//==============================================================================
class EqGraph : public juce::Component
{
public:
    explicit EqGraph (RdeqAudioProcessor&);

    void setRangeDb (int db);

    void paint (juce::Graphics&) override;
    void resized() override;

    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    void updatePlot();
    void rebuildCache();
    float freqToX (float freq) const;
    float xToFreq (float x) const;
    float gainToY (float gainDb) const;
    float yToGain (float y) const;
    juce::Point<float> nodePosition (int slot) const;
    int hitTest (juce::Point<float> p) const;
    void drawGrid (juce::Graphics&) const;
    void showContextMenu (int slotHit, juce::Point<float> position);
    void addBandAt (juce::Point<float> position);

    RdeqAudioProcessor& processor;
    eq::BandModel& model;

    juce::Rectangle<float> plot;
    int rangeDb = 18;

    int hoverSlot = -1;
    int dragSlot = -1;
    juce::uint32 limitMessageUntil = 0;

    // Valores pre-calculados para desenhar as curvas rapidamente
    int cachedWidth = -1;
    double cachedSampleRate = 0.0;
    std::vector<float> px;
    std::vector<std::complex<double>> z1, z2;
    std::vector<double> totalDb, bandDb;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EqGraph)
};

//==============================================================================
// Painel da banda selecionada
//==============================================================================
class BandPanel : public juce::Component
{
public:
    BandPanel (eq::BandModel&, juce::AudioProcessorValueTreeState&);

    void refresh();                      // le o modelo e atualiza os controles
    void setRangeDb (int db);
    std::function<void (int)> onRangeChanged;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    eq::BandModel& model;

    juce::Label titleLabel;
    juce::ComboBox typeBox;
    juce::Slider freqSlider, gainSlider, qSlider;
    juce::Label freqLabel, gainLabel, qLabel;
    juce::ToggleButton enableButton { "ATIVA" };
    juce::TextButton deleteButton { "EXCLUIR" };
    juce::TextButton addButton { "+ BANDA" };
    juce::Label rangeLabel;
    juce::ComboBox rangeBox;
    juce::Slider outSlider;
    juce::Label outLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outAttachment;

    juce::Colour swatch { 0xff2ee66b };
    bool hasSelection = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BandPanel)
};

//==============================================================================
class RdeqAudioProcessorEditor : public juce::AudioProcessorEditor,
                                 private juce::Timer
{
public:
    explicit RdeqAudioProcessorEditor (RdeqAudioProcessor&);
    ~RdeqAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    RdeqAudioProcessor& processorRef;
    RdeqLookAndFeel lookAndFeel;

    EqGraph graph;
    BandPanel panel;
    juce::Label countLabel;

    std::uint32_t lastVersion = 0xffffffffu;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RdeqAudioProcessorEditor)
};
