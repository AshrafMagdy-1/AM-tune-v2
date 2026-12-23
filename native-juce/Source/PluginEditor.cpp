#include "PluginEditor.h"
#include "Maqamat.h"
#include <cmath>

namespace {
const juce::Colour kBgDark     (0xff0d1117);
const juce::Colour kPanelBg    (0xff161b22);
const juce::Colour kCardBorder (0xff30363d);
const juce::Colour kAccentBlue (0xff2f81f7);
const juce::Colour kAccentCyan (0xff58a6ff);
const juce::Colour kGreen      (0xff3fb950);
const juce::Colour kRed        (0xfff85149);
const juce::Colour kTextMain   (0xffe6edf3);
const juce::Colour kTextMuted  (0xff8b949e);
} // namespace

ArabTuneLookAndFeel::ArabTuneLookAndFeel() {
    setColour(juce::ResizableWindow::backgroundColourId, kBgDark);
    setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff0d1117));
    setColour(juce::ComboBox::textColourId, kTextMain);
    setColour(juce::ComboBox::outlineColourId, kCardBorder);
    setColour(juce::PopupMenu::backgroundColourId, kPanelBg);
    setColour(juce::PopupMenu::textColourId, kTextMain);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, kAccentBlue);
    setColour(juce::Slider::textBoxTextColourId, kTextMain);
    setColour(juce::Slider::textBoxBackgroundColourId, kBgDark);
    setColour(juce::Slider::textBoxOutlineColourId, kCardBorder);
    setColour(juce::Label::textColourId, kTextMuted);
}

void ArabTuneLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float rotaryStartAngle,
                                           float rotaryEndAngle, juce::Slider&) {
    const float radius = static_cast<float>(juce::jmin(width, height)) * 0.5f - 6.0f;
    const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Outer track arc
    juce::Path bgArc;
    bgArc.addCentredArc(cx, cy, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(juce::Colour(0xff21262d));
    g.strokePath(bgArc, juce::PathStrokeType(4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Active value arc
    if (sliderPos > 0.001f) {
        juce::Path valArc;
        valArc.addCentredArc(cx, cy, radius, radius, 0.0f, rotaryStartAngle, angle, true);
        g.setColour(kAccentBlue);
        g.strokePath(valArc, juce::PathStrokeType(4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Inner dial circle
    const float innerR = radius - 6.0f;
    g.setColour(kPanelBg);
    g.fillEllipse(cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f);
    g.setColour(kCardBorder);
    g.drawEllipse(cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f, 1.2f);

    // Pointer line
    juce::Path p;
    const float pLen = innerR * 0.72f;
    p.addRoundedRectangle(-1.5f, -pLen, 3.0f, pLen * 0.55f, 1.5f);
    p.applyTransform(juce::AffineTransform::rotation(angle).translated(cx, cy));
    g.setColour(kAccentCyan);
    g.fillPath(p);
}

void ArabTuneLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& btn,
                                           bool isHover, bool) {
    auto b = btn.getLocalBounds().toFloat().reduced(1.0f);
    const bool on = btn.getToggleState();
    const bool isBypass = btn.getButtonText().equalsIgnoreCase("Bypass");
    const juce::Colour activeCol = isBypass ? kRed : kAccentBlue;

    g.setColour(on ? activeCol.withAlpha(0.22f) : (isHover ? juce::Colour(0xff21262d) : kBgDark));
    g.fillRoundedRectangle(b, 6.0f);
    g.setColour(on ? activeCol : kCardBorder);
    g.drawRoundedRectangle(b, 6.0f, 1.3f);

    g.setColour(on ? kTextMain : kTextMuted);
    g.setFont(juce::Font(juce::FontOptions(12.5f, juce::Font::bold)));
    g.drawText(btn.getButtonText(), b, juce::Justification::centred);
}

// ============================================================================
// PitchDisplayComponent
// ============================================================================
void PitchDisplayComponent::setTelemetry(float inHz, float tgtHz, float dCents, float inPk, float outPk, bool voiced) {
    inputHz = inHz;
    targetHz = tgtHz;
    deltaCents = dCents;
    inPeak = juce::jlimit(0.0f, 1.0f, inPk);
    outPeak = juce::jlimit(0.0f, 1.0f, outPk);
    isVoiced = voiced;
    repaint();
}

juce::String PitchDisplayComponent::freqToNoteLabel(float hz) {
    if (hz <= 10.0f) return "--";
    static const char* names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const double midi = 69.0 + 12.0 * std::log2(static_cast<double>(hz) / 440.0);
    const double qSteps = std::round(midi * 2.0); // 24-TET quarter-tone steps
    const int semi = static_cast<int>(std::floor(qSteps / 2.0));
    const bool isQuarter = (static_cast<int>(std::abs(qSteps)) % 2) == 1;
    const int pc = ((semi % 12) + 12) % 12;
    const int oct = (semi / 12) - 1;
    return juce::String(names[pc]) + (isQuarter ? "+" : "") + juce::String(oct);
}

void PitchDisplayComponent::paint(juce::Graphics& g) {
    auto bounds = getLocalBounds().toFloat();
    g.setColour(kPanelBg);
    g.fillRoundedRectangle(bounds, 10.0f);
    g.setColour(kCardBorder);
    g.drawRoundedRectangle(bounds.reduced(0.5f), 10.0f, 1.0f);

    // Reserve right 76px for IN/OUT meters
    auto meterArea = bounds.removeFromRight(76.0f).reduced(10.0f, 12.0f);
    auto gaugeArea = bounds.reduced(14.0f, 8.0f);

    const float cx = gaugeArea.getCentreX();
    const float cy = gaugeArea.getBottom() - 18.0f;
    const float radius = juce::jmin(gaugeArea.getWidth() * 0.42f, gaugeArea.getHeight() - 28.0f);

    const float startAngle = -juce::MathConstants<float>::pi * 0.42f;
    const float endAngle   =  juce::MathConstants<float>::pi * 0.42f;

    juce::Path arc;
    arc.addCentredArc(cx, cy, radius, radius, 0.0f, startAngle, endAngle, true);
    g.setColour(juce::Colour(0xff21262d));
    g.strokePath(arc, juce::PathStrokeType(6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Tick marks (-100, -50, 0, +50, +100)
    const int ticks[5] = { -100, -50, 0, 50, 100 };
    g.setFont(juce::Font(juce::FontOptions(11.0f)));
    for (int t : ticks) {
        const float norm = (static_cast<float>(t) + 100.0f) / 200.0f;
        const float a = startAngle + norm * (endAngle - startAngle) - juce::MathConstants<float>::halfPi;
        const float x1 = cx + std::cos(a) * (radius - 9.0f);
        const float y1 = cy + std::sin(a) * (radius - 9.0f);
        const float x2 = cx + std::cos(a) * (radius + 5.0f);
        const float y2 = cy + std::sin(a) * (radius + 5.0f);
        g.setColour(t == 0 ? kGreen : kTextMuted);
        g.drawLine(x1, y1, x2, y2, t == 0 ? 2.0f : 1.2f);
    }

    // Needle
    const float clamped = juce::jlimit(-100.0f, 100.0f, deltaCents);
    const float needleNorm = (clamped + 100.0f) / 200.0f;
    const float needleAngle = startAngle + needleNorm * (endAngle - startAngle) - juce::MathConstants<float>::halfPi;
    const float nx = cx + std::cos(needleAngle) * (radius - 12.0f);
    const float ny = cy + std::sin(needleAngle) * (radius - 12.0f);
    g.setColour(isVoiced ? (std::abs(clamped) < 12.0f ? kGreen : kAccentCyan) : kTextMuted.withAlpha(0.45f));
    g.drawLine(cx, cy, nx, ny, 2.8f);
    g.fillEllipse(cx - 4.0f, cy - 4.0f, 8.0f, 8.0f);

    // Text readouts: INPUT | CENTER | TARGET
    g.setColour(kTextMuted);
    g.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
    g.drawText("INPUT", static_cast<int>(gaugeArea.getX()), static_cast<int>(gaugeArea.getY() + 4), 110, 16, juce::Justification::left);
    g.drawText("TARGET", static_cast<int>(gaugeArea.getRight() - 110), static_cast<int>(gaugeArea.getY() + 4), 110, 16, juce::Justification::right);

    g.setColour(kTextMain);
    g.setFont(juce::Font(juce::FontOptions(18.0f, juce::Font::bold)));
    g.drawText(isVoiced ? freqToNoteLabel(inputHz) : "--",
               static_cast<int>(gaugeArea.getX()), static_cast<int>(gaugeArea.getY() + 22), 110, 24, juce::Justification::left);
    g.drawText(isVoiced ? freqToNoteLabel(targetHz) : "--",
               static_cast<int>(gaugeArea.getRight() - 110), static_cast<int>(gaugeArea.getY() + 22), 110, 24, juce::Justification::right);

    g.setColour(kTextMuted);
    g.setFont(juce::Font(juce::FontOptions(11.5f)));
    g.drawText(isVoiced ? juce::String(inputHz, 1) + " Hz" : "-- Hz",
               static_cast<int>(gaugeArea.getX()), static_cast<int>(gaugeArea.getY() + 46), 110, 16, juce::Justification::left);
    g.drawText(isVoiced ? juce::String(targetHz, 1) + " Hz" : "-- Hz",
               static_cast<int>(gaugeArea.getRight() - 110), static_cast<int>(gaugeArea.getY() + 46), 110, 16, juce::Justification::right);

    // Center cents readout
    g.setColour(isVoiced ? kAccentCyan : kTextMuted);
    g.setFont(juce::Font(juce::FontOptions(13.0f, juce::Font::bold)));
    const juce::String cText = isVoiced ? ((deltaCents >= 0 ? "+" : "") + juce::String(static_cast<int>(std::round(deltaCents))) + " c") : "0 c";
    g.drawText(cText, static_cast<int>(cx - 50), static_cast<int>(gaugeArea.getBottom() - 18), 100, 18, juce::Justification::centred);

    // IN & OUT vertical level meters
    auto drawMeter = [&](juce::Rectangle<float> r, float lvl, const juce::String& lbl) {
        auto bar = r.withTrimmedBottom(16.0f);
        g.setColour(kBgDark);
        g.fillRoundedRectangle(bar, 3.0f);
        g.setColour(kCardBorder);
        g.drawRoundedRectangle(bar, 3.0f, 1.0f);
        const float fillH = bar.getHeight() * juce::jlimit(0.0f, 1.0f, std::sqrt(lvl));
        if (fillH > 1.0f) {
            auto fillRect = bar.withTop(bar.getBottom() - fillH).reduced(1.5f);
            g.setColour(lvl > 0.9f ? kRed : (lvl > 0.65f ? juce::Colour(0xffd29922) : kGreen));
            g.fillRoundedRectangle(fillRect, 2.0f);
        }
        g.setColour(kTextMuted);
        g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
        g.drawText(lbl, r.withTop(bar.getBottom() + 2.0f), juce::Justification::centred);
    };

    auto inBox  = meterArea.removeFromLeft(meterArea.getWidth() * 0.5f).reduced(4.0f, 0.0f);
    auto outBox = meterArea.reduced(4.0f, 0.0f);
    drawMeter(inBox, inPeak, "IN");
    drawMeter(outBox, outPeak, "OUT");
}

// ============================================================================
// KeyboardStripComponent
// ============================================================================
void KeyboardStripComponent::updateScale(arabtune::ArabTuneDSP& dsp, int rootIndex, bool halfFlat) {
    activeSemis.fill(false);
    quarterSemis.fill(false);
    const int rootQ = rootIndex * 2 - (halfFlat ? 1 : 0);
    for (int cell = 0; cell < 24; ++cell) {
        if (dsp.getCellState(cell) == arabtune::CELL_SCALE) {
            const int q = ((rootQ + cell) % 24 + 24) % 24;
            const int semi = q / 2;
            activeSemis[static_cast<size_t>(semi)] = true;
            if ((q % 2) == 1) quarterSemis[static_cast<size_t>(semi)] = true;
        }
    }
    repaint();
}

void KeyboardStripComponent::paint(juce::Graphics& g) {
    static const char* noteNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    auto b = getLocalBounds().toFloat();
    const float w = b.getWidth() / 12.0f;
    for (int i = 0; i < 12; ++i) {
        auto cell = juce::Rectangle<float>(b.getX() + i * w, b.getY(), w, b.getHeight()).reduced(1.5f);
        const bool active = activeSemis[static_cast<size_t>(i)];
        const bool qTone  = quarterSemis[static_cast<size_t>(i)];
        g.setColour(active ? kAccentBlue.withAlpha(0.28f) : kBgDark);
        g.fillRoundedRectangle(cell, 4.0f);
        g.setColour(active ? kAccentBlue : kCardBorder);
        g.drawRoundedRectangle(cell, 4.0f, 1.0f);

        g.setColour(active ? kTextMain : kTextMuted);
        g.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
        g.drawText(noteNames[i], cell.withTrimmedBottom(qTone ? 11.0f : 0.0f), juce::Justification::centred);
        if (qTone) {
            g.setColour(kAccentCyan);
            g.setFont(juce::Font(juce::FontOptions(9.5f, juce::Font::bold)));
            g.drawText("1/2b", cell.withTop(cell.getCentreY() + 2.0f), juce::Justification::centred);
        }
    }
}

// ============================================================================
// CentsGridComponent
// ============================================================================
CentsGridComponent::CentsGridComponent(arabtune::ArabTuneDSP& dspRef) : dsp(dspRef) {}

int CentsGridComponent::hitTestCell(juce::Point<int> pos, int& outRow) const {
    auto b = getLocalBounds().toFloat().reduced(8.0f, 6.0f);
    b.removeFromTop(20.0f); // header
    const float labelW = 54.0f;
    auto grid = b.withTrimmedLeft(labelW);
    if (!grid.contains(pos.toFloat())) return -1;

    const float rowH = grid.getHeight() / 2.0f;
    outRow = (pos.y - grid.getY()) < rowH ? 0 : 1; // 0 = Bypass, 1 = Scale
    const int col = static_cast<int>((pos.x - grid.getX()) / (grid.getWidth() / 24.0f));
    return juce::jlimit(0, 23, col);
}

void CentsGridComponent::mouseDown(const juce::MouseEvent& e) {
    int row = -1;
    const int col = hitTestCell(e.getPosition(), row);
    if (col < 0) return;

    const uint8_t cur = dsp.getCellState(col);
    if (row == 0) {
        dsp.setCellState(col, cur == arabtune::CELL_BYPASS ? arabtune::CELL_OFF : arabtune::CELL_BYPASS);
    } else {
        if (e.mods.isRightButtonDown()) {
            const int next = (dsp.getCentOffset(col) + 5 > 45) ? -45 : (dsp.getCentOffset(col) + 5);
            dsp.setCentOffset(col, static_cast<int8_t>(next));
        } else {
            dsp.setCellState(col, cur == arabtune::CELL_SCALE ? arabtune::CELL_OFF : arabtune::CELL_SCALE);
        }
    }
    repaint();
}

void CentsGridComponent::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) {
    int row = -1;
    const int col = hitTestCell(e.getPosition(), row);
    if (col >= 0 && row == 1 && dsp.getCellState(col) == arabtune::CELL_SCALE) {
        const int delta = wheel.deltaY > 0.0f ? 2 : -2;
        dsp.setCentOffset(col, static_cast<int8_t>(dsp.getCentOffset(col) + delta));
        repaint();
    }
}

void CentsGridComponent::paint(juce::Graphics& g) {
    auto b = getLocalBounds().toFloat();
    g.setColour(kPanelBg);
    g.fillRoundedRectangle(b, 10.0f);
    g.setColour(kCardBorder);
    g.drawRoundedRectangle(b.reduced(0.5f), 10.0f, 1.0f);

    auto inner = b.reduced(8.0f, 6.0f);
    auto hdr = inner.removeFromTop(20.0f);
    const float labelW = 54.0f;
    auto hdrGrid = hdr.withTrimmedLeft(labelW);
    const float colW = hdrGrid.getWidth() / 24.0f;

    g.setColour(kTextMuted);
    g.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
    g.drawText("Cents", hdr.withWidth(labelW), juce::Justification::centredLeft);

    for (int i = 0; i < 24; ++i) {
        auto hc = juce::Rectangle<float>(hdrGrid.getX() + i * colW, hdrGrid.getY(), colW, hdrGrid.getHeight());
        g.setColour((i % 2 == 0) ? kTextMuted : kTextMuted.withAlpha(0.55f));
        g.setFont(juce::Font(juce::FontOptions(9.5f)));
        g.drawText(juce::String(i * 50), hc, juce::Justification::centred);
    }

    const float rowH = inner.getHeight() / 2.0f;
    auto row0 = inner.removeFromTop(rowH);
    auto row1 = inner;

    g.setColour(kTextMuted);
    g.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
    g.drawText("Bypass", row0.withWidth(labelW), juce::Justification::centredLeft);
    g.drawText("Scale",  row1.withWidth(labelW), juce::Justification::centredLeft);

    auto grid0 = row0.withTrimmedLeft(labelW);
    auto grid1 = row1.withTrimmedLeft(labelW);

    for (int i = 0; i < 24; ++i) {
        const uint8_t st = dsp.getCellState(i);
        const int off = dsp.getCentOffset(i);

        auto c0 = juce::Rectangle<float>(grid0.getX() + i * colW, grid0.getY(), colW, grid0.getHeight()).reduced(1.5f, 3.0f);
        const bool isBy = (st == arabtune::CELL_BYPASS);
        g.setColour(isBy ? kRed.withAlpha(0.35f) : kBgDark);
        g.fillRoundedRectangle(c0, 3.5f);
        g.setColour(isBy ? kRed : kCardBorder);
        g.drawRoundedRectangle(c0, 3.5f, 1.0f);

        auto c1 = juce::Rectangle<float>(grid1.getX() + i * colW, grid1.getY(), colW, grid1.getHeight()).reduced(1.5f, 3.0f);
        const bool isSc = (st == arabtune::CELL_SCALE);
        g.setColour(isSc ? kAccentBlue.withAlpha(0.35f) : kBgDark);
        g.fillRoundedRectangle(c1, 3.5f);
        g.setColour(isSc ? kAccentBlue : kCardBorder);
        g.drawRoundedRectangle(c1, 3.5f, 1.0f);

        if (isSc && off != 0) {
            g.setColour(kAccentCyan);
            g.setFont(juce::Font(juce::FontOptions(8.5f, juce::Font::bold)));
            g.drawText((off > 0 ? "+" : "") + juce::String(off), c1, juce::Justification::centred);
        }
    }
}

// ============================================================================
// ArabTuneAudioProcessorEditor
// ============================================================================
ArabTuneAudioProcessorEditor::ArabTuneAudioProcessorEditor(ArabTuneAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p),
      centsGrid(p.getDSP()) {
    setLookAndFeel(&laf);
    setSize(920, 620);

    addAndMakeVisible(bypassBtn);
    addAndMakeVisible(pitchDisplay);

    setupKnob(correctionKnob, correctionLbl, "Correction", "%");
    setupKnob(vibratoKnob,    vibratoLbl,    "Vibrato",    "%");
    setupKnob(retuneKnob,     retuneLbl,     "Retune",     " ms");

    static const char* notes[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    for (int i = 0; i < 12; ++i) rootBox.addItem(notes[i], i + 1);

    const auto& maqamat = arabtune::getBuiltinMaqamat();
    for (int i = 0; i < static_cast<int>(maqamat.size()); ++i) {
        scaleBox.addItem(juce::String(maqamat[static_cast<size_t>(i)].en), i + 1);
    }

    addAndMakeVisible(rootLbl);
    addAndMakeVisible(rootBox);
    addAndMakeVisible(halfFlatBtn);
    addAndMakeVisible(tuningLbl);
    addAndMakeVisible(tuningSlider);
    tuningSlider.setSliderStyle(juce::Slider::IncDecButtons);
    tuningSlider.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 64, 24);
    tuningSlider.setTextValueSuffix(" Hz");

    addAndMakeVisible(scaleLbl);
    addAndMakeVisible(scaleBox);
    addAndMakeVisible(keyboardStrip);

    inputTypeBox.addItem("Soprano", 1);
    inputTypeBox.addItem("Alto-Tenor", 2);
    inputTypeBox.addItem("Low Male", 3);
    inputTypeBox.addItem("Instrument", 4);
    inputTypeBox.addItem("Bass Instrument", 5);

    addAndMakeVisible(inputTypeLbl);
    addAndMakeVisible(inputTypeBox);

    setupKnob(flexKnob,      flexLbl,      "Flex Tune", "%");
    setupKnob(transposeKnob, transposeLbl, "Transpose", " st");
    setupKnob(throatKnob,    throatLbl,    "Throat",    "%");

    addAndMakeVisible(formantBtn);
    addAndMakeVisible(lowLatencyBtn);
    addAndMakeVisible(centsGrid);

    auto& apvts = audioProcessor.apvts;
    bypassAtt     = std::make_unique<BtnAtt>(apvts, "bypass",     bypassBtn);
    correctionAtt = std::make_unique<SliderAtt>(apvts, "correction", correctionKnob);
    vibratoAtt    = std::make_unique<SliderAtt>(apvts, "vibrato",    vibratoKnob);
    retuneAtt     = std::make_unique<SliderAtt>(apvts, "retune",     retuneKnob);
    rootAtt       = std::make_unique<ComboAtt>(apvts, "rootNote",   rootBox);
    halfFlatAtt   = std::make_unique<BtnAtt>(apvts, "halfFlat",   halfFlatBtn);
    tuningAtt     = std::make_unique<SliderAtt>(apvts, "tuning",     tuningSlider);
    scaleAtt      = std::make_unique<ComboAtt>(apvts, "maqam",      scaleBox);
    inputTypeAtt  = std::make_unique<ComboAtt>(apvts, "inputType",  inputTypeBox);
    flexAtt       = std::make_unique<SliderAtt>(apvts, "flexTune",   flexKnob);
    transposeAtt  = std::make_unique<SliderAtt>(apvts, "transpose",  transposeKnob);
    formantAtt    = std::make_unique<BtnAtt>(apvts, "formant",    formantBtn);
    throatAtt     = std::make_unique<SliderAtt>(apvts, "throat",     throatKnob);
    lowLatencyAtt = std::make_unique<BtnAtt>(apvts, "lowLatency", lowLatencyBtn);

    lastMaqamSeen = static_cast<int>(*apvts.getRawParameterValue("maqam"));
    startTimerHz(30);
}

ArabTuneAudioProcessorEditor::~ArabTuneAudioProcessorEditor() {
    stopTimer();
    setLookAndFeel(nullptr);
}

void ArabTuneAudioProcessorEditor::setupKnob(juce::Slider& s, juce::Label& l,
                                             const juce::String& text, const juce::String& suffix) {
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 18);
    s.setTextValueSuffix(suffix);
    addAndMakeVisible(s);

    l.setText(text, juce::dontSendNotification);
    l.setJustificationType(juce::Justification::centred);
    l.setFont(juce::Font(juce::FontOptions(11.5f, juce::Font::bold)));
    addAndMakeVisible(l);
}

void ArabTuneAudioProcessorEditor::timerCallback() {
    auto& dsp = audioProcessor.getDSP();
    const auto& tel = dsp.getTelemetry();
    pitchDisplay.setTelemetry(
        tel.inputFreqHz.load(std::memory_order_relaxed),
        tel.targetFreqHz.load(std::memory_order_relaxed),
        tel.deltaCents.load(std::memory_order_relaxed),
        tel.inPeak.load(std::memory_order_relaxed),
        tel.outPeak.load(std::memory_order_relaxed),
        tel.isVoiced.load(std::memory_order_relaxed)
    );

    const int maqamIdx = static_cast<int>(*audioProcessor.apvts.getRawParameterValue("maqam"));
    if (maqamIdx != lastMaqamSeen) {
        lastMaqamSeen = maqamIdx;
        const auto& presets = arabtune::getBuiltinMaqamat();
        if (maqamIdx >= 0 && maqamIdx < static_cast<int>(presets.size())) {
            const auto& preset = presets[static_cast<size_t>(maqamIdx)];
            if (auto* pRoot = audioProcessor.apvts.getParameter("rootNote")) {
                pRoot->setValueNotifyingHost(pRoot->convertTo0to1(static_cast<float>(preset.rootIndex)));
            }
            if (auto* pHalf = audioProcessor.apvts.getParameter("halfFlat")) {
                pHalf->setValueNotifyingHost(preset.halfFlat ? 1.0f : 0.0f);
            }
        }
        centsGrid.repaint();
    }

    const int rootIdx = static_cast<int>(*audioProcessor.apvts.getRawParameterValue("rootNote"));
    const bool hf = *audioProcessor.apvts.getRawParameterValue("halfFlat") > 0.5f;
    keyboardStrip.updateScale(dsp, rootIdx, hf);
}

void ArabTuneAudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(kBgDark);

    // Header bar
    auto hdr = getLocalBounds().removeFromTop(44);
    g.setColour(kPanelBg);
    g.fillRect(hdr);
    g.setColour(kCardBorder);
    g.drawLine(0.0f, 44.0f, static_cast<float>(getWidth()), 44.0f, 1.0f);

    g.setColour(kTextMain);
    g.setFont(juce::Font(juce::FontOptions(17.0f, juce::Font::bold)));
    g.drawText("Arab-Tune", 16, 0, 120, 44, juce::Justification::centredLeft);

    g.setColour(kAccentCyan);
    g.setFont(juce::Font(juce::FontOptions(12.0f, juce::Font::bold)));
    g.drawText("v1.7  |  MohammedAudio  |  24-TET Maqam Auto-Tune", 118, 2, 380, 42, juce::Justification::centredLeft);

    // Panel backgrounds for Row 2 and Row 3
    auto area = getLocalBounds().reduced(12).withTrimmedTop(44);
    area.removeFromTop(148); // pitchDisplay
    area.removeFromTop(8);
    auto row2 = area.removeFromTop(168);
    auto leftCard  = row2.removeFromLeft(340);
    row2.removeFromLeft(10);
    auto rightCard = row2;

    g.setColour(kPanelBg);
    g.fillRoundedRectangle(leftCard.toFloat(), 10.0f);
    g.fillRoundedRectangle(rightCard.toFloat(), 10.0f);
    g.setColour(kCardBorder);
    g.drawRoundedRectangle(leftCard.toFloat().reduced(0.5f), 10.0f, 1.0f);
    g.drawRoundedRectangle(rightCard.toFloat().reduced(0.5f), 10.0f, 1.0f);

    area.removeFromTop(8);
    auto row3 = area.removeFromTop(118);
    g.setColour(kPanelBg);
    g.fillRoundedRectangle(row3.toFloat(), 10.0f);
    g.setColour(kCardBorder);
    g.drawRoundedRectangle(row3.toFloat().reduced(0.5f), 10.0f, 1.0f);
}

void ArabTuneAudioProcessorEditor::resized() {
    auto hdr = getLocalBounds().removeFromTop(44).reduced(14, 8);
    bypassBtn.setBounds(hdr.removeFromRight(92));

    auto area = getLocalBounds().reduced(12).withTrimmedTop(44);
    pitchDisplay.setBounds(area.removeFromTop(148));
    area.removeFromTop(8);

    auto row2 = area.removeFromTop(168);
    auto leftCard = row2.removeFromLeft(340).reduced(12, 10);
    row2.removeFromLeft(10);
    auto rightCard = row2.reduced(14, 10);

    // 3 knobs in leftCard
    const int kw = leftCard.getWidth() / 3;
    auto layoutKnob = [](juce::Rectangle<int> box, juce::Label& lbl, juce::Slider& s) {
        lbl.setBounds(box.removeFromTop(18));
        s.setBounds(box.reduced(2));
    };
    layoutKnob(leftCard.removeFromLeft(kw), correctionLbl, correctionKnob);
    layoutKnob(leftCard.removeFromLeft(kw), vibratoLbl,    vibratoKnob);
    layoutKnob(leftCard,                     retuneLbl,     retuneKnob);

    // Right card: Root + 1/2b + Tuning on top, Scale + Keyboard below
    auto rTop = rightCard.removeFromTop(52);
    auto rootCol = rTop.removeFromLeft(150);
    rootLbl.setBounds(rootCol.removeFromTop(18));
    rootBox.setBounds(rootCol.removeFromLeft(90).reduced(0, 2));
    halfFlatBtn.setBounds(rootCol.reduced(4, 2));

    rTop.removeFromLeft(16);
    auto tuneCol = rTop.removeFromLeft(160);
    tuningLbl.setBounds(tuneCol.removeFromTop(18));
    tuningSlider.setBounds(tuneCol.reduced(0, 2));

    rTop.removeFromLeft(16);
    scaleLbl.setBounds(rTop.removeFromTop(18));
    scaleBox.setBounds(rTop.reduced(0, 2));

    rightCard.removeFromTop(12);
    keyboardStrip.setBounds(rightCard.removeFromTop(64));

    area.removeFromTop(8);
    auto row3 = area.removeFromTop(118).reduced(12, 8);
    auto inCol = row3.removeFromLeft(165);
    inCol.removeFromTop(18);
    inputTypeLbl.setBounds(inCol.getX(), row3.getY(), 150, 18);
    inputTypeBox.setBounds(inCol.removeFromTop(30));

    row3.removeFromLeft(14);
    layoutKnob(row3.removeFromLeft(110), flexLbl,      flexKnob);
    layoutKnob(row3.removeFromLeft(110), transposeLbl, transposeKnob);
    auto formCol = row3.removeFromLeft(115).reduced(8, 28);
    formantBtn.setBounds(formCol);
    layoutKnob(row3.removeFromLeft(110), throatLbl,    throatKnob);
    auto llCol = row3.removeFromLeft(125).reduced(8, 28);
    lowLatencyBtn.setBounds(llCol);

    area.removeFromTop(8);
    centsGrid.setBounds(area);
}

juce::AudioProcessorEditor* ArabTuneAudioProcessor::createEditor() {
    return new ArabTuneAudioProcessorEditor(*this);
}
