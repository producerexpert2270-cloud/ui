#include "PluginEditor.h"
#include "UiText.h"

namespace
{
    const juce::Colour greenBright (0xff2ee66b);
    const juce::Colour greenDark   (0xff0f6b36);
    const juce::Colour mint        (0xffb9ffd2);
    const juce::Colour textWhite   (0xffeef5f0);
    const juce::Colour textGrey    (0xff93a69a);
    const juce::Colour outline     (0xff26332b);
    const juce::Colour panelBg     (0xff0b0f0c);

    juce::Font boldFont (float height)  { return juce::Font (juce::FontOptions (height, juce::Font::bold)); }
    juce::Font plainFont (float height) { return juce::Font (juce::FontOptions (height)); }

    juce::String formatFreq (float f)
    {
        return f >= 1000.0f ? juce::String (f / 1000.0f, 2) + " kHz" : juce::String (f, 1) + " Hz";
    }

    juce::String formatGain (float g)
    {
        return (g > 0.0f ? "+" : "") + juce::String (g, 1) + " dB";
    }
}

//==============================================================================
// Estilo dos botoes (knobs brancos, botoes liga/desliga, menus)
//==============================================================================
RdeqLookAndFeel::RdeqLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, textWhite);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff0b100d));
    setColour (juce::Slider::textBoxOutlineColourId, outline);
    setColour (juce::Slider::textBoxHighlightColourId, greenDark);
    setColour (juce::TextEditor::textColourId, textWhite);
    setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff0b100d));
    setColour (juce::TextEditor::highlightColourId, greenDark);
    setColour (juce::CaretComponent::caretColourId, greenBright);
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff0b100d));
    setColour (juce::ComboBox::textColourId, textWhite);
    setColour (juce::ComboBox::outlineColourId, outline);
    setColour (juce::ComboBox::arrowColourId, greenBright);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff0b100d));
    setColour (juce::PopupMenu::textColourId, textWhite);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, greenDark);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::TextButton::buttonColourId, juce::Colour (0xff111612));
    setColour (juce::TextButton::textColourOffId, textWhite);
    setColour (juce::TextButton::textColourOnId, textWhite);
}

void RdeqLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                        float pos, float startAngle, float endAngle, juce::Slider& slider)
{
    const bool enabled = slider.isEnabled();
    if (! enabled)
        g.beginTransparencyLayer (0.35f);

    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);

    const float arcRadius = radius - 2.0f;

    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, endAngle, true);
    g.setColour (juce::Colour (0xff1c261f));
    g.strokePath (track, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path value;
    value.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, angle, true);
    g.setColour (greenBright);
    g.strokePath (value, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float knobRadius = radius - 9.0f;

    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (centre.x - knobRadius, centre.y - knobRadius + 2.5f, knobRadius * 2.0f, knobRadius * 2.0f);

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xffffffff), centre.x - knobRadius * 0.5f, centre.y - knobRadius * 0.8f,
                                             juce::Colour (0xffb4bab6), centre.x + knobRadius * 0.6f, centre.y + knobRadius,
                                             false));
    g.fillEllipse (centre.x - knobRadius, centre.y - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f);

    g.setColour (juce::Colour (0xff7d847f));
    g.drawEllipse (centre.x - knobRadius, centre.y - knobRadius, knobRadius * 2.0f, knobRadius * 2.0f, 1.0f);

    juce::Path pointer;
    pointer.addRoundedRectangle (-1.8f, -knobRadius + 4.0f, 3.6f, knobRadius * 0.45f, 1.6f);
    g.setColour (juce::Colour (0xff0b100d));
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre));

    if (! enabled)
        g.endTransparencyLayer();
}

void RdeqLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                                        bool highlighted, bool /*down*/)
{
    const auto r = button.getLocalBounds().toFloat().reduced (2.0f);
    const bool on = button.getToggleState();
    const float alpha = button.isEnabled() ? 1.0f : 0.4f;

    g.setColour ((on ? juce::Colour (0xff0e2a18) : juce::Colour (0xff111612)).withMultipliedAlpha (alpha));
    g.fillRoundedRectangle (r, 7.0f);

    g.setColour ((on ? greenBright : juce::Colour (0xffdfe5e1).withAlpha (highlighted ? 1.0f : 0.8f)).withMultipliedAlpha (alpha));
    g.drawRoundedRectangle (r, 7.0f, 1.5f);

    const auto led = juce::Rectangle<float> (9.0f, 9.0f).withCentre ({ r.getX() + 18.0f, r.getCentreY() });
    if (on)
    {
        g.setColour (greenBright.withAlpha (0.22f * alpha));
        g.fillEllipse (led.expanded (5.0f));
    }
    g.setColour ((on ? greenBright : juce::Colour (0xff2b3a31)).withMultipliedAlpha (alpha));
    g.fillEllipse (led);

    g.setColour (textWhite.withMultipliedAlpha (alpha));
    g.setFont (boldFont (13.0f));
    g.drawText (button.getButtonText(), r.withTrimmedLeft (30.0f), juce::Justification::centredLeft);
}

//==============================================================================
float findFreeFrequency (const eq::BandModel& model)
{
    std::vector<float> used;
    for (int i = 0; i < model.getCapacity(); ++i)
        if (model.slot (i).exists.load())
            used.push_back (model.slot (i).freq.load());

    if (used.empty())
        return 1000.0f;

    // Testa varias frequencias e escolhe a mais distante de todas as bandas existentes
    float best = 1000.0f, bestDistance = -1.0f;

    for (int k = 0; k <= 40; ++k)
    {
        const float f = 40.0f * std::pow (400.0f, (float) k / 40.0f); // 40 Hz a 16 kHz
        float nearest = 1.0e9f;

        for (float u : used)
            nearest = std::min (nearest, std::abs (std::log (f / u)));

        if (nearest > bestDistance)
        {
            bestDistance = nearest;
            best = f;
        }
    }

    return best;
}

//==============================================================================
// Grafico
//==============================================================================
EqGraph::EqGraph (RdeqAudioProcessor& p)
    : processor (p), model (p.getBandModel())
{
    setWantsKeyboardFocus (true);
}

void EqGraph::setRangeDb (int db)
{
    rangeDb = juce::jlimit (6, 24, db);
    repaint();
}

void EqGraph::updatePlot()
{
    plot = getLocalBounds().toFloat().reduced (0.0f, 14.0f);
}

void EqGraph::resized()
{
    updatePlot();
}

float EqGraph::freqToX (float freq) const
{
    const float f = juce::jlimit (eq::minFreq, eq::maxFreq, freq);
    return plot.getX() + plot.getWidth() * std::log (f / eq::minFreq) / std::log (eq::maxFreq / eq::minFreq);
}

float EqGraph::xToFreq (float x) const
{
    const float t = juce::jlimit (0.0f, 1.0f, (x - plot.getX()) / plot.getWidth());
    return eq::minFreq * std::pow (eq::maxFreq / eq::minFreq, t);
}

float EqGraph::gainToY (float gainDb) const
{
    return plot.getCentreY() - (gainDb / (float) rangeDb) * (plot.getHeight() * 0.5f);
}

float EqGraph::yToGain (float y) const
{
    return (plot.getCentreY() - y) / (plot.getHeight() * 0.5f) * (float) rangeDb;
}

juce::Point<float> EqGraph::nodePosition (int slot) const
{
    const auto& m = model.slot (slot);
    const float x = freqToX (m.freq.load());
    const float gain = eq::usesGain (m.type.load()) ? m.gain.load() : 0.0f;
    const float y = juce::jlimit (plot.getY(), plot.getBottom(), gainToY (gain));
    return { x, y };
}

int EqGraph::hitTest (juce::Point<float> p) const
{
    const float r2 = 13.0f * 13.0f;

    const int selected = model.getSelectedSlot();
    if (selected >= 0 && nodePosition (selected).getDistanceSquaredFrom (p) <= r2)
        return selected;

    for (int i = model.getCapacity() - 1; i >= 0; --i)
        if (model.slot (i).exists.load() && nodePosition (i).getDistanceSquaredFrom (p) <= r2)
            return i;

    return -1;
}

void EqGraph::rebuildCache()
{
    double sr = processor.getSampleRate();
    if (sr <= 0.0)
        sr = 44100.0;

    const int w = getWidth();
    if (w == cachedWidth && sr == cachedSampleRate && ! px.empty())
        return;

    cachedWidth = w;
    cachedSampleRate = sr;

    const int n = juce::jmax (8, w / 2 + 1);
    px.resize ((size_t) n);
    z1.resize ((size_t) n);
    z2.resize ((size_t) n);

    for (int i = 0; i < n; ++i)
    {
        const float x = plot.getX() + plot.getWidth() * (float) i / (float) (n - 1);
        const double w0 = juce::MathConstants<double>::twoPi * (double) xToFreq (x) / sr;

        px[(size_t) i] = x;
        z1[(size_t) i] = std::polar (1.0, -w0);
        z2[(size_t) i] = std::polar (1.0, -2.0 * w0);
    }
}

void EqGraph::drawGrid (juce::Graphics& g) const
{
    // Linhas verticais (frequencia)
    for (int decade = 10; decade <= 10000; decade *= 10)
    {
        for (int k = 1; k <= 9; ++k)
        {
            const float f = (float) (decade * k);
            if (f < eq::minFreq || f > eq::maxFreq)
                continue;

            const float x = freqToX (f);
            g.setColour (k == 1 ? juce::Colour (0xff223028) : juce::Colour (0xff141c17));
            g.drawVerticalLine ((int) x, plot.getY(), plot.getBottom());
        }
    }

    g.setFont (plainFont (10.0f));
    g.setColour (juce::Colour (0xff6f8577));

    static const float labelFreqs[] = { 20, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000 };
    for (float f : labelFreqs)
    {
        const juce::String text = f >= 1000.0f ? juce::String ((int) (f / 1000.0f)) + "k" : juce::String ((int) f);
        const float x = juce::jlimit (plot.getX() + 14.0f, plot.getRight() - 14.0f, freqToX (f));
        g.drawText (text, juce::Rectangle<float> (x - 18.0f, plot.getBottom() + 1.0f, 36.0f, 12.0f), juce::Justification::centred);
    }

    // Linhas horizontais (ganho)
    const int step = rangeDb <= 6 ? 2 : (rangeDb <= 12 ? 3 : 6);

    for (int d = -(rangeDb / step) * step; d <= rangeDb; d += step)
    {
        const float y = gainToY ((float) d);

        g.setColour (d == 0 ? juce::Colour (0xff3a4d41) : juce::Colour (0xff17201a));
        g.drawHorizontalLine ((int) y, plot.getX(), plot.getRight());

        g.setColour (juce::Colour (0xff6f8577));
        g.drawText ((d > 0 ? "+" : "") + juce::String (d),
                    juce::Rectangle<float> (plot.getRight() - 36.0f, y - 12.0f, 32.0f, 12.0f),
                    juce::Justification::centredRight);
    }
}

void EqGraph::paint (juce::Graphics& g)
{
    updatePlot();
    rebuildCache();

    const auto area = getLocalBounds().toFloat();

    g.setGradientFill (juce::ColourGradient::vertical (juce::Colour (0xff0f1411), area.getY(),
                                                       juce::Colour (0xff050706), area.getBottom()));
    g.fillRoundedRectangle (area, 10.0f);

    drawGrid (g);

    const int cap = model.getCapacity();
    const int np = (int) px.size();
    const double sr = cachedSampleRate;

    // ---- Curvas ----
    g.saveState();
    g.reduceClipRegion (plot.toNearestInt());

    totalDb.assign ((size_t) np, 0.0);
    bandDb.resize ((size_t) np);

    const float y0 = gainToY (0.0f);
    const double limitDb = (double) rangeDb * 1.6;

    for (int s = 0; s < cap; ++s)
    {
        const auto& m = model.slot (s);
        if (! m.exists.load() || ! m.enabled.load())
            continue;

        eq::Coeffs c[2];
        const int stages = eq::makeBandCoeffs (m.type.load(), sr, (double) m.freq.load(),
                                               (double) m.gain.load(), (double) m.q.load(), c);

        for (int i = 0; i < np; ++i)
        {
            double db = 0.0;
            for (int k = 0; k < stages; ++k)
                db += eq::magnitudeDb (c[k], z1[(size_t) i], z2[(size_t) i]);

            bandDb[(size_t) i] = db;
            totalDb[(size_t) i] += db;
        }

        const juce::Colour colour (m.colour.load());
        const bool selected = m.selected.load();

        juce::Path fill;
        fill.startNewSubPath (px.front(), y0);
        for (int i = 0; i < np; ++i)
            fill.lineTo (px[(size_t) i], gainToY ((float) juce::jlimit (-limitDb, limitDb, bandDb[(size_t) i])));
        fill.lineTo (px.back(), y0);
        fill.closeSubPath();

        g.setColour (colour.withAlpha (selected ? 0.30f : 0.13f));
        g.fillPath (fill);

        if (selected)
        {
            g.setColour (colour.withAlpha (0.9f));
            g.strokePath (fill, juce::PathStrokeType (1.2f));
        }
    }

    // Curva total (a soma de todas as bandas ativas)
    juce::Path total;
    for (int i = 0; i < np; ++i)
    {
        const float y = gainToY ((float) juce::jlimit (-limitDb, limitDb, totalDb[(size_t) i]));
        if (i == 0)
            total.startNewSubPath (px[0], y);
        else
            total.lineTo (px[(size_t) i], y);
    }

    g.setColour (mint.withAlpha (0.18f));
    g.strokePath (total, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (mint);
    g.strokePath (total, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.restoreState();

    // ---- Nos (bandas) ----
    for (int s = 0; s < cap; ++s)
    {
        const auto& m = model.slot (s);
        if (! m.exists.load())
            continue;

        const auto pos = nodePosition (s);
        const juce::Colour colour (m.colour.load());
        const bool enabled = m.enabled.load();
        const bool selected = m.selected.load();
        const bool hot = (s == hoverSlot || s == dragSlot);
        const float r = selected ? 9.5f : 8.0f;

        if (hot)
        {
            g.setColour (colour.withAlpha (0.25f));
            g.fillEllipse (pos.x - r - 6.0f, pos.y - r - 6.0f, (r + 6.0f) * 2.0f, (r + 6.0f) * 2.0f);
        }

        if (selected)
        {
            g.setColour (juce::Colours::white.withAlpha (0.9f));
            g.drawEllipse (pos.x - r - 3.5f, pos.y - r - 3.5f, (r + 3.5f) * 2.0f, (r + 3.5f) * 2.0f, 1.5f);
        }

        const juce::Rectangle<float> dot (pos.x - r, pos.y - r, r * 2.0f, r * 2.0f);

        if (enabled)
        {
            g.setColour (colour);
            g.fillEllipse (dot);
            g.setColour (juce::Colour (0xff050706));
            g.drawEllipse (dot, 1.5f);
            g.setColour (juce::Colour (0xff050706));
        }
        else
        {
            g.setColour (juce::Colour (0xff0b0f0c));
            g.fillEllipse (dot);
            g.setColour (colour.withAlpha (0.6f));
            g.drawEllipse (dot, 1.5f);
            g.setColour (colour.withAlpha (0.6f));
        }

        g.setFont (boldFont (10.0f));
        g.drawText (juce::String (m.id.load()), dot, juce::Justification::centred);
    }

    // ---- Texto de valores perto do no (ao passar o mouse ou arrastar) ----
    const int labelSlot = dragSlot >= 0 ? dragSlot : hoverSlot;
    if (labelSlot >= 0 && model.slot (labelSlot).exists.load())
    {
        const auto& m = model.slot (labelSlot);
        const int type = m.type.load();

        juce::String text = formatFreq (m.freq.load());
        if (eq::usesGain (type)) text += "   " + formatGain (m.gain.load());
        if (eq::usesQ (type))    text += "   Q " + juce::String (m.q.load(), 2);

        const auto pos = nodePosition (labelSlot);
        auto box = juce::Rectangle<float> (text.length() * 6.4f + 20.0f, 20.0f).withCentre ({ pos.x, pos.y - 26.0f });
        box = box.constrainedWithin (area.reduced (4.0f));

        g.setColour (juce::Colour (0xe6050706));
        g.fillRoundedRectangle (box, 5.0f);
        g.setColour (juce::Colour (m.colour.load()).withAlpha (0.8f));
        g.drawRoundedRectangle (box, 5.0f, 1.0f);
        g.setColour (textWhite);
        g.setFont (boldFont (11.0f));
        g.drawText (text, box, juce::Justification::centred);
    }

    // ---- Dicas ----
    if (model.getNumBands() == 0)
    {
        g.setColour (textGrey);
        g.setFont (boldFont (15.0f));
        g.drawText (uiText (RDEQ_TXT ("Duplo clique para adicionar uma banda")), area, juce::Justification::centred);
    }

    if (juce::Time::getMillisecondCounter() < limitMessageUntil)
    {
        g.setColour (juce::Colour (0xffff6b6b));
        g.setFont (boldFont (13.0f));
        g.drawText (uiText (RDEQ_TXT ("Limite de bandas atingido")), area.withHeight (28.0f).translated (0.0f, 8.0f),
                    juce::Justification::centred);
    }

    g.setColour (outline);
    g.drawRoundedRectangle (area.reduced (0.5f), 10.0f, 1.0f);
}

//==============================================================================
// Interacao com o mouse e o teclado
//==============================================================================
void EqGraph::mouseMove (const juce::MouseEvent& e)
{
    const int hit = hitTest (e.position);

    if (hit != hoverSlot)
    {
        hoverSlot = hit;
        setMouseCursor (hit >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void EqGraph::mouseExit (const juce::MouseEvent&)
{
    if (hoverSlot != -1)
    {
        hoverSlot = -1;
        repaint();
    }
}

void EqGraph::mouseDown (const juce::MouseEvent& e)
{
    grabKeyboardFocus();

    const int hit = hitTest (e.position);

    if (e.mods.isPopupMenu())
    {
        showContextMenu (hit, e.position);
        return;
    }

    if (hit >= 0)
    {
        model.select (hit);
        dragSlot = hit;
    }
    else
    {
        model.select (-1);
    }

    repaint();
}

void EqGraph::mouseDrag (const juce::MouseEvent& e)
{
    if (dragSlot < 0 || ! model.slot (dragSlot).exists.load())
        return;

    model.setFreq (dragSlot, xToFreq (e.position.x));

    if (eq::usesGain (model.slot (dragSlot).type.load()))
        model.setGain (dragSlot, yToGain (e.position.y));

    repaint();
}

void EqGraph::mouseUp (const juce::MouseEvent&)
{
    dragSlot = -1;
    repaint();
}

void EqGraph::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
        return;

    const int hit = hitTest (e.position);

    if (hit >= 0)
        model.setEnabled (hit, ! model.slot (hit).enabled.load());
    else
        addBandAt (e.position);

    repaint();
}

void EqGraph::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    const int hit = hitTest (e.position);

    if (hit < 0 || ! eq::usesQ (model.slot (hit).type.load()))
        return;

    model.setQ (hit, model.slot (hit).q.load() * std::exp (wheel.deltaY * 1.2f));
    repaint();
}

bool EqGraph::keyPressed (const juce::KeyPress& key)
{
    if (key == juce::KeyPress::deleteKey || key == juce::KeyPress::backspaceKey)
    {
        const int selected = model.getSelectedSlot();

        if (selected >= 0)
        {
            model.removeBand (selected);
            hoverSlot = -1;
            repaint();
            return true;
        }
    }

    return false;
}

void EqGraph::addBandAt (juce::Point<float> position)
{
    const int slot = model.addBand (eq::Bell, xToFreq (position.x), yToGain (position.y));

    if (slot < 0)
    {
        limitMessageUntil = juce::Time::getMillisecondCounter() + 2000;

        juce::Component::SafePointer<EqGraph> safe (this);
        juce::Timer::callAfterDelay (2100, [safe] { if (safe != nullptr) safe->repaint(); });
    }

    repaint();
}

void EqGraph::showContextMenu (int slotHit, juce::Point<float> position)
{
    juce::PopupMenu menu;

    if (slotHit >= 0)
    {
        model.select (slotHit);

        const int current = model.slot (slotHit).type.load();
        juce::PopupMenu types;
        for (int t = 0; t < eq::numTypes; ++t)
            types.addItem (100 + t, eq::typeName (t), true, t == current);

        menu.addSubMenu ("Tipo de filtro", types);
        menu.addItem (1, model.slot (slotHit).enabled.load() ? "Desativar banda" : "Ativar banda");
        menu.addSeparator();
        menu.addItem (2, "Excluir banda");
    }
    else
    {
        menu.addItem (3, "Adicionar banda aqui");
    }

    juce::Component::SafePointer<EqGraph> safe (this);

    menu.showMenuAsync (juce::PopupMenu::Options(), [safe, slotHit, position] (int result)
    {
        if (safe == nullptr || result == 0)
            return;

        auto& m = safe->model;

        if (result == 1)       m.setEnabled (slotHit, ! m.slot (slotHit).enabled.load());
        else if (result == 2)  m.removeBand (slotHit);
        else if (result == 3)  safe->addBandAt (position);
        else if (result >= 100) m.setType (slotHit, result - 100);

        safe->repaint();
    });
}

//==============================================================================
// Painel da banda selecionada
//==============================================================================
BandPanel::BandPanel (eq::BandModel& m, juce::AudioProcessorValueTreeState& apvts)
    : model (m)
{
    titleLabel.setFont (boldFont (14.0f));
    titleLabel.setColour (juce::Label::textColourId, textWhite);
    addAndMakeVisible (titleLabel);

    for (int t = 0; t < eq::numTypes; ++t)
        typeBox.addItem (eq::typeName (t), t + 1);

    typeBox.onChange = [this]
    {
        const int s = model.getSelectedSlot();
        if (s >= 0)
        {
            model.setType (s, typeBox.getSelectedId() - 1);
            refresh();
        }
    };
    addAndMakeVisible (typeBox);

    auto setupKnob = [this] (juce::Slider& slider, juce::Label& label, const juce::String& text)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 92, 20);
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                    juce::MathConstants<float>::pi * 2.75f, true);
        addAndMakeVisible (slider);

        label.setText (text, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (boldFont (11.0f));
        label.setColour (juce::Label::textColourId, textGrey);
        addAndMakeVisible (label);
    };

    setupKnob (freqSlider, freqLabel, "FREQ");
    setupKnob (gainSlider, gainLabel, "GAIN");
    setupKnob (qSlider,    qLabel,    "Q");
    setupKnob (outSlider,  outLabel,  uiText (RDEQ_TXT ("SA\u00cdDA")));

    // Frequencia: escala logaritmica de 20 Hz a 20 kHz
    freqSlider.setNormalisableRange (juce::NormalisableRange<double> (
        (double) eq::minFreq, (double) eq::maxFreq,
        [] (double s, double e, double v) { return s * std::pow (e / s, v); },
        [] (double s, double e, double v) { return std::log (v / s) / std::log (e / s); },
        [] (double s, double e, double v) { return juce::jlimit (s, e, v); }));
    freqSlider.setValue (1000.0, juce::dontSendNotification);
    freqSlider.setDoubleClickReturnValue (true, 1000.0);
    freqSlider.textFromValueFunction = [] (double v) { return formatFreq ((float) v); };
    freqSlider.valueFromTextFunction = [] (const juce::String& t)
    {
        const auto s = t.trim().toLowerCase();
        return s.retainCharacters ("0123456789.").getDoubleValue() * (s.contains ("k") ? 1000.0 : 1.0);
    };

    gainSlider.setRange ((double) eq::minGain, (double) eq::maxGain, 0.1);
    gainSlider.setDoubleClickReturnValue (true, 0.0);
    gainSlider.textFromValueFunction = [] (double v) { return formatGain ((float) v); };
    gainSlider.valueFromTextFunction = [] (const juce::String& t) { return t.retainCharacters ("0123456789.-+").getDoubleValue(); };

    qSlider.setNormalisableRange (juce::NormalisableRange<double> (
        (double) eq::minQ, (double) eq::maxQ,
        [] (double s, double e, double v) { return s * std::pow (e / s, v); },
        [] (double s, double e, double v) { return std::log (v / s) / std::log (e / s); },
        [] (double s, double e, double v) { return juce::jlimit (s, e, v); }));
    qSlider.setValue (1.0, juce::dontSendNotification);
    qSlider.setDoubleClickReturnValue (true, 1.0);
    qSlider.textFromValueFunction = [] (double v) { return juce::String (v, 2); };
    qSlider.valueFromTextFunction = [] (const juce::String& t) { return t.retainCharacters ("0123456789.").getDoubleValue(); };

    freqSlider.onValueChange = [this] { const int s = model.getSelectedSlot(); if (s >= 0) model.setFreq (s, (float) freqSlider.getValue()); };
    gainSlider.onValueChange = [this] { const int s = model.getSelectedSlot(); if (s >= 0) model.setGain (s, (float) gainSlider.getValue()); };
    qSlider.onValueChange    = [this] { const int s = model.getSelectedSlot(); if (s >= 0) model.setQ (s, (float) qSlider.getValue()); };

    // Ganho de saida (parametro do plug-in, automatizavel no FL Studio)
    outAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "out_gain", outSlider);

    addAndMakeVisible (enableButton);
    enableButton.onClick = [this]
    {
        const int s = model.getSelectedSlot();
        if (s >= 0)
            model.setEnabled (s, enableButton.getToggleState());
    };

    addAndMakeVisible (deleteButton);
    deleteButton.onClick = [this]
    {
        const int s = model.getSelectedSlot();
        if (s >= 0)
        {
            model.removeBand (s);
            refresh();
        }
    };

    addAndMakeVisible (addButton);
    addButton.onClick = [this]
    {
        model.addBand (eq::Bell, findFreeFrequency (model), 0.0f);
        refresh();
    };

    rangeLabel.setText (uiText (RDEQ_TXT ("ESCALA")), juce::dontSendNotification);
    rangeLabel.setFont (boldFont (11.0f));
    rangeLabel.setColour (juce::Label::textColourId, textGrey);
    addAndMakeVisible (rangeLabel);

    rangeBox.addItem ("6 dB", 1);
    rangeBox.addItem ("12 dB", 2);
    rangeBox.addItem ("18 dB", 3);
    rangeBox.addItem ("24 dB", 4);
    rangeBox.setSelectedId (3, juce::dontSendNotification);
    rangeBox.onChange = [this] { if (onRangeChanged) onRangeChanged (6 * rangeBox.getSelectedId()); };
    addAndMakeVisible (rangeBox);

    refresh();
}

void BandPanel::setRangeDb (int db)
{
    rangeBox.setSelectedId (juce::jlimit (1, 4, db / 6), juce::dontSendNotification);
}

void BandPanel::refresh()
{
    const int s = model.getSelectedSlot();
    hasSelection = s >= 0;

    if (hasSelection)
    {
        const auto& m = model.slot (s);
        const int type = m.type.load();

        swatch = juce::Colour (m.colour.load());
        titleLabel.setText ("BANDA " + juce::String (m.id.load()), juce::dontSendNotification);
        typeBox.setSelectedId (type + 1, juce::dontSendNotification);

        if (! freqSlider.isMouseButtonDown()) freqSlider.setValue ((double) m.freq.load(), juce::dontSendNotification);
        if (! gainSlider.isMouseButtonDown()) gainSlider.setValue ((double) m.gain.load(), juce::dontSendNotification);
        if (! qSlider.isMouseButtonDown())    qSlider.setValue ((double) m.q.load(), juce::dontSendNotification);

        enableButton.setToggleState (m.enabled.load(), juce::dontSendNotification);

        gainSlider.setEnabled (eq::usesGain (type));
        qSlider.setEnabled (eq::usesQ (type));
    }
    else
    {
        titleLabel.setText (uiText (RDEQ_TXT ("Nenhuma banda selecionada")), juce::dontSendNotification);
        typeBox.setSelectedId (0, juce::dontSendNotification);
        gainSlider.setEnabled (false);
        qSlider.setEnabled (false);
    }

    typeBox.setEnabled (hasSelection);
    freqSlider.setEnabled (hasSelection);
    enableButton.setEnabled (hasSelection);
    deleteButton.setEnabled (hasSelection);
    addButton.setEnabled (model.getNumBands() < model.getCapacity());

    repaint();
}

void BandPanel::paint (juce::Graphics& g)
{
    const auto area = getLocalBounds().toFloat();

    g.setColour (panelBg);
    g.fillRoundedRectangle (area, 10.0f);
    g.setColour (outline);
    g.drawRoundedRectangle (area.reduced (0.5f), 10.0f, 1.0f);

    if (hasSelection)
    {
        g.setColour (swatch.withAlpha (0.3f));
        g.fillEllipse (13.0f, 13.0f, 18.0f, 18.0f);
        g.setColour (swatch);
        g.fillEllipse (17.0f, 17.0f, 10.0f, 10.0f);
    }
}

void BandPanel::resized()
{
    auto area = getLocalBounds().reduced (14, 10);

    // Coluna da esquerda: titulo, tipo, ativa/excluir
    auto left = area.removeFromLeft (210);
    titleLabel.setBounds (left.removeFromTop (24).withTrimmedLeft (22));
    left.removeFromTop (6);
    typeBox.setBounds (left.removeFromTop (28));
    left.removeFromTop (10);
    auto buttons = left.removeFromTop (30);
    enableButton.setBounds (buttons.removeFromLeft (100));
    buttons.removeFromLeft (8);
    deleteButton.setBounds (buttons);
    area.removeFromLeft (10);

    // Coluna da direita: adicionar, escala e ganho de saida
    auto right = area.removeFromRight (270);
    auto outCell = right.removeFromRight (104);
    outLabel.setBounds (outCell.removeFromTop (16));
    outSlider.setBounds (outCell);
    right.removeFromRight (10);
    addButton.setBounds (right.removeFromTop (30));
    right.removeFromTop (10);
    rangeLabel.setBounds (right.removeFromTop (16));
    rangeBox.setBounds (right.removeFromTop (28));

    // Botoes de frequencia, ganho e Q
    const int knobWidth = juce::jmin (112, area.getWidth() / 3);

    auto placeKnob = [&area, knobWidth] (juce::Label& label, juce::Slider& slider)
    {
        auto cell = area.removeFromLeft (knobWidth);
        label.setBounds (cell.removeFromTop (16));
        slider.setBounds (cell);
    };

    placeKnob (freqLabel, freqSlider);
    placeKnob (gainLabel, gainSlider);
    placeKnob (qLabel, qSlider);
}

//==============================================================================
// Janela principal
//==============================================================================
RdeqAudioProcessorEditor::RdeqAudioProcessorEditor (RdeqAudioProcessor& p)
    : AudioProcessorEditor (&p),
      processorRef (p),
      graph (p),
      panel (p.getBandModel(), p.apvts)
{
    setLookAndFeel (&lookAndFeel);

    addAndMakeVisible (graph);
    addAndMakeVisible (panel);

    countLabel.setJustificationType (juce::Justification::centredRight);
    countLabel.setFont (boldFont (12.0f));
    countLabel.setColour (juce::Label::textColourId, textGrey);
    addAndMakeVisible (countLabel);

    const int range = processorRef.displayRangeDb.load();
    graph.setRangeDb (range);
    panel.setRangeDb (range);
    panel.onRangeChanged = [this] (int db)
    {
        processorRef.displayRangeDb = db;
        graph.setRangeDb (db);
    };

    setResizable (true, true);
    setResizeLimits (820, 540, 2200, 1400);
    setSize (1000, 640);

    startTimerHz (30);
}

RdeqAudioProcessorEditor::~RdeqAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void RdeqAudioProcessorEditor::timerCallback()
{
    auto& model = processorRef.getBandModel();
    const auto version = model.getVersion();

    // So atualiza quando alguma banda mudou (pelo grafico, pelo painel ou ao carregar um projeto)
    if (version != lastVersion)
    {
        lastVersion = version;
        panel.refresh();
        graph.repaint();
        countLabel.setText ("BANDAS  " + juce::String (model.getNumBands()) + " / " + juce::String (model.getCapacity()),
                            juce::dontSendNotification);
    }
}

void RdeqAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff111612), 0.0f, 0.0f,
                                             juce::Colour (0xff040504), 0.0f, (float) getHeight(), false));
    g.fillAll();

    g.setColour (juce::Colour (0xff1d261f));
    g.drawRect (getLocalBounds(), 1);

    g.setColour (textWhite);
    g.setFont (boldFont (26.0f));
    g.drawText ("RDEQ", 16, 10, 120, 34, juce::Justification::centredLeft);

    g.setColour (greenBright);
    g.setFont (boldFont (11.0f));
    g.drawText ("DYNAMIC EQUALIZER", 110, 18, 200, 20, juce::Justification::centredLeft);
}

void RdeqAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (12);

    auto header = area.removeFromTop (36);
    countLabel.setBounds (header.removeFromRight (200));

    area.removeFromTop (6);
    panel.setBounds (area.removeFromBottom (140));
    area.removeFromBottom (8);
    graph.setBounds (area);
}
