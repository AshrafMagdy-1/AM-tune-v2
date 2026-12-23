#include "PluginEditor.h"
#include "Maqamat.h"
#include <cmath>

namespace {
const juce::Colour kShellBg      (0xff10141a);
const juce::Colour kIoBarBg      (0xff171c24);
const juce::Colour kIoBarBorder  (0xff262e3a);
const juce::Colour kFrameTop     (0xff12151a);
const juce::Colour kFrameBot     (0xff08090b);
const juce::Colour kFrameBorder  (0xff2a313b);

const juce::Colour kDispTop      (0xff132236);
const juce::Colour kDispBot      (0xff06090f);
const juce::Colour kDispBorder   (0xff1c2838);

const juce::Colour kStripTop     (0xff686b70);
const juce::Colour kStripBot     (0xff54575c);
const juce::Colour kStripBorder  (0xff767a80);
const juce::Colour kSubStripTop  (0xff5c6065);
const juce::Colour kSubStripBot  (0xff4b4e53);

const juce::Colour kBlue         (0xff0073cb);
const juce::Colour kBlueGlow     (0xff38bdf8);
const juce::Colour kTargetCyan   (0xff5cc8ff);
const juce::Colour kGold         (0xffe6b84a);
const juce::Colour kAmber        (0xffd99a3a);
const juce::Colour kGreen        (0xff22c55e);
const juce::Colour kRed          (0xffef4444);

const juce::Colour kDarkCtrl     (0xff1e2229);
const juce::Colour kCellOff      (0xff262b33);
const juce::Colour kTextMain     (0xffe6e8ec);
const juce::Colour kTextMuted    (0xff8b98a8);
} // namespace

ArabTuneLookAndFeel::ArabTuneLookAndFeel() {
    setColour(juce::ResizableWindow::backgroundColourId, kShellBg);
    setColour(juce::ComboBox::backgroundColourId, kDarkCtrl);
    setColour(juce::ComboBox::textColourId, kTextMain);
    setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff3a404a));
    setColour(juce::PopupMenu::backgroundColourId, kIoBarBg);
    setColour(juce::PopupMenu::textColourId, kTextMain);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, kBlue);
    setColour(juce::Slider::textBoxTextColourId, kTextMain);
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::Label::textColourId, kTextMain);
}

void ArabTuneLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float rotaryStartAngle,
                                           float rotaryEndAngle, juce::Slider&) {
    const float radius = static_cast<float>(juce::jmin(width, height)) * 0.5f - 4.0f;
    const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Outer dark groove
    juce::Path bgArc;
    bgArc.addCentredArc(cx, cy, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(juce::Colour(0xff23272e));
    g.strokePath(bgArc, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Gold/Amber active value arc
    if (sliderPos > 0.001f) {
        juce::Path valArc;
        valArc.addCentredArc(cx, cy, radius, radius, 0.0f, rotaryStartAngle, angle, true);
        g.setColour(kGold);
        g.strokePath(valArc, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Metallic dark inner dial
    const float innerR = radius - 4.5f;
    juce::ColourGradient dialGrad(juce::Colour(0xff2a2f38), cx, cy - innerR,
                                  juce::Colour(0xff14171c), cx, cy + innerR, false);
    g.setGradientFill(dialGrad);
    g.fillEllipse(cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f);
    g.setColour(juce::Colour(0xff101318));
    g.drawEllipse(cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f, 1.5f);

    // Crisp pointer tick
    juce::Path p;
    const float pLen = innerR * 0.78f;
    p.addRoundedRectangle(-1.3f, -pLen, 2.6f, pLen * 0.55f, 1.2f);
    p.applyTransform(juce::AffineTransform::rotation(angle).translated(cx, cy));
    g.setColour(kTextMain);
    g.fillPath(p);
}

void ArabTuneLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& btn,
                                           bool isHover, bool) {
    auto b = btn.getLocalBounds().toFloat().reduced(1.0f);
    const bool on = btn.getToggleState();
    const bool isBypass = btn.getButtonText().equalsIgnoreCase("Bypass");
    const bool isHalfFlat = btn.getButtonText().contains("1/2");

    juce::Colour bg = isHover ? juce::Colour(0xff2f3846) : juce::Colour(0xff242b35);
    juce::Colour border = juce::Colour(0xff353f4d);
    juce::Colour txtCol = kTextMain;

    if (on) {
        if (isBypass) {
            bg = kAmber;
            border = juce::Colour(0xfff0b454);
            txtCol = juce::Colour(0xff111111);
        } else {
            bg = kBlue;
            border = juce::Colour(0xff2196f3);
            txtCol = juce::Colours::white;
        }
    } else if (isHalfFlat) {
        bg = kDarkCtrl;
    }

    const float rad = (btn.getButtonText() == "Formant" || btn.getButtonText() == "Low Latency") ? b.getHeight() * 0.5f : 6.0f;
    g.setColour(bg);
    g.fillRoundedRectangle(b, rad);
    g.setColour(border);
    g.drawRoundedRectangle(b, rad, 1.0f);

    g.setColour(txtCol);
    g.setFont(juce::Font(juce::FontOptions(12.0f, juce::Font::bold)));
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
    const double qSteps = std::round(midi * 2.0);
    const int semi = static_cast<int>(std::floor(qSteps / 2.0));
    const bool isQuarter = (static_cast<int>(std::abs(qSteps)) % 2) == 1;
    const int pc = ((semi % 12) + 12) % 12;
    const int oct = (semi / 12) - 1;
    return juce::String(names[pc]) + (isQuarter ? "+" : "") + juce::String(oct);
}

void PitchDisplayComponent::paint(juce::Graphics& g) {
    auto b = getLocalBounds().toFloat();
    juce::ColourGradient grad(kDispTop, b.getCentreX(), b.getY(),
                              kDispBot, b.getCentreX(), b.getBottom(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(b, 10.0f);
    g.setColour(kDispBorder);
    g.drawRoundedRectangle(b.reduced(0.5f), 10.0f, 1.0f);

    // Shallow downward-smiling curve spanning width
    const float leftX  = b.getX() + 54.0f;
    const float rightX = b.getRight() - 54.0f;
    const float midX   = b.getCentreX();
    const float edgeY  = b.getY() + 26.0f;
    const float midY   = b.getY() + 68.0f;

    juce::Path curve;
    curve.startNewSubPath(leftX, edgeY);
    curve.quadraticTo(midX, midY, rightX, edgeY);
    g.setColour(kBlue.withAlpha(0.45f));
    g.strokePath(curve, juce::PathStrokeType(2.0f));

    // Scale labels along curve (-100, -50, 0, +50, +100)
    g.setFont(juce::Font(juce::FontOptions(11.0f)));
    g.setColour(kTextMuted);
    g.drawText("-100", static_cast<int>(leftX - 18), static_cast<int>(edgeY + 14), 36, 16, juce::Justification::centred);
    g.drawText("-50",  static_cast<int>(leftX + (midX - leftX) * 0.5f - 18), static_cast<int>(edgeY + 34), 36, 16, juce::Justification::centred);
    g.drawText("0",    static_cast<int>(midX - 15), static_cast<int>(midY + 6), 30, 16, juce::Justification::centred);
    g.drawText("+50",  static_cast<int>(midX + (rightX - midX) * 0.5f - 18), static_cast<int>(edgeY + 34), 36, 16, juce::Justification::centred);
    g.drawText("+100", static_cast<int>(rightX - 18), static_cast<int>(edgeY + 14), 36, 16, juce::Justification::centred);

    // Vertical glowing indicator bar
    const float clamped = juce::jlimit(-100.0f, 100.0f, deltaCents);
    const float t = (clamped + 100.0f) / 200.0f;
    const float indX = leftX + t * (rightX - leftX);
    const float curveY = (1.0f - t) * (1.0f - t) * edgeY + 2.0f * (1.0f - t) * t * ((edgeY + midY) * 0.5f) + t * t * edgeY;
    const bool locked = isVoiced && std::abs(clamped) < 10.0f;
    const juce::Colour indCol = locked ? kGreen : kBlue;

    g.setColour(indCol.withAlpha(isVoiced ? 0.32f : 0.14f));
    g.fillRoundedRectangle(indX - 6.0f, curveY - 22.0f, 12.0f, 44.0f, 5.0f);
    g.setColour(indCol.withAlpha(isVoiced ? 1.0f : 0.45f));
    g.fillRoundedRectangle(indX - 2.5f, curveY - 19.0f, 5.0f, 38.0f, 2.5f);

    // Bottom readouts: INPUT | CENTER CENTS/HZ | TARGET | HORIZONTAL IN/OUT METERS
    const int botY = static_cast<int>(b.getBottom()) - 48;
    g.setColour(juce::Colour(0xff5b738c));
    g.setFont(juce::Font(juce::FontOptions(9.5f, juce::Font::bold)));
    g.drawText("INPUT",  static_cast<int>(b.getX() + 18), botY, 90, 14, juce::Justification::left);
    g.drawText("TARGET", static_cast<int>(b.getRight() - 250), botY, 90, 14, juce::Justification::left);

    g.setFont(juce::Font(juce::FontOptions(17.0f, juce::Font::bold)));
    g.setColour(kTextMain);
    g.drawText(isVoiced ? freqToNoteLabel(inputHz) : "--",
               static_cast<int>(b.getX() + 18), botY + 14, 110, 24, juce::Justification::left);
    g.setColour(kTargetCyan);
    g.drawText(isVoiced ? freqToNoteLabel(targetHz) : "--",
               static_cast<int>(b.getRight() - 250), botY + 14, 110, 24, juce::Justification::left);

    // Center cents + Hz
    g.setColour(kGold);
    g.setFont(juce::Font(juce::FontOptions(13.0f, juce::Font::bold)));
    const juce::String cStr = isVoiced ? ((deltaCents >= 0 ? "+" : "") + juce::String(static_cast<int>(std::round(deltaCents))) + " c") : "0 c";
    g.drawText(cStr, static_cast<int>(midX - 50), botY + 4, 100, 18, juce::Justification::centred);
    g.setColour(juce::Colour(0xff6f86a0));
    g.setFont(juce::Font(juce::FontOptions(11.0f)));
    g.drawText(isVoiced ? juce::String(inputHz, 1) + " Hz" : "-- Hz",
               static_cast<int>(midX - 50), botY + 22, 100, 16, juce::Justification::centred);

    // Horizontal IN / OUT meters on bottom-right
    auto drawHMeter = [&](int yPos, float lvl, const juce::String& lbl, juce::Colour c1, juce::Colour c2) {
        const float xStart = b.getRight() - 144.0f;
        g.setColour(juce::Colour(0xff7c8b9c));
        g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
        g.drawText(lbl, static_cast<int>(xStart), yPos - 2, 24, 12, juce::Justification::right);

        juce::Rectangle<float> track(xStart + 30.0f, static_cast<float>(yPos), 100.0f, 6.0f);
        g.setColour(juce::Colour(0xff141a22));
        g.fillRoundedRectangle(track, 3.0f);
        const float wFill = track.getWidth() * juce::jlimit(0.0f, 1.0f, std::sqrt(lvl));
        if (wFill > 1.0f) {
            juce::ColourGradient mg(c1, track.getX(), track.getY(), c2, track.getRight(), track.getY(), false);
            g.setGradientFill(mg);
            g.fillRoundedRectangle(track.withWidth(wFill), 3.0f);
        }
    };
    drawHMeter(botY + 12, inPeak,  "IN",  kBlue, kBlueGlow);
    drawHMeter(botY + 28, outPeak, "OUT", juce::Colour(0xff16a34a), juce::Colour(0xff4ade80));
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
    g.setColour(juce::Colour(0xff1b1e24));
    g.fillRoundedRectangle(b, 5.0f);

    const float w = b.getWidth() / 12.0f;
    for (int i = 0; i < 12; ++i) {
        auto cell = juce::Rectangle<float>(b.getX() + i * w, b.getY(), w, b.getHeight()).reduced(1.5f, 2.0f);
        const bool active = activeSemis[static_cast<size_t>(i)];
        const bool qTone  = quarterSemis[static_cast<size_t>(i)];

        g.setColour(active ? kBlue : kDarkCtrl);
        g.fillRoundedRectangle(cell, 3.0f);
        g.setColour(active ? juce::Colour(0xff38bdf8) : juce::Colour(0xff2c313b));
        g.drawRoundedRectangle(cell, 3.0f, 1.0f);

        g.setColour(active ? juce::Colours::white : kTextMuted);
        g.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
        g.drawText(noteNames[i], cell.withTrimmedBottom(qTone ? 10.0f : 0.0f), juce::Justification::centred);
        if (qTone) {
            g.setColour(juce::Colour(0xffbae6fd));
            g.setFont(juce::Font(juce::FontOptions(8.5f, juce::Font::bold)));
            g.drawText("1/2", cell.withTop(cell.getCentreY() + 2.0f), juce::Justification::centred);
        }
    }
}

// ============================================================================
// CentsGridComponent
// ============================================================================
CentsGridComponent::CentsGridComponent(arabtune::ArabTuneDSP& dspRef) : dsp(dspRef) {}

int CentsGridComponent::hitTestCell(juce::Point<int> pos, int& outRow) const {
    auto b = getLocalBounds().toFloat().reduced(8.0f, 4.0f);
    b.removeFromTop(18.0f);
    const float labelW = 54.0f;
    auto grid = b.withTrimmedLeft(labelW);
    if (!grid.contains(pos.toFloat())) return -1;

    const float rowH = grid.getHeight() / 2.0f;
    outRow = (pos.y - grid.getY()) < rowH ? 0 : 1;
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
    auto inner = getLocalBounds().toFloat().reduced(8.0f, 4.0f);
    auto hdr = inner.removeFromTop(18.0f);
    const float labelW = 54.0f;
    auto hdrGrid = hdr.withTrimmedLeft(labelW);
    const float colW = hdrGrid.getWidth() / 24.0f;

    g.setColour(kTextMuted);
    g.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
    g.drawText("Cents", hdr.withWidth(labelW), juce::Justification::centredLeft);

    for (int i = 0; i < 24; ++i) {
        auto hc = juce::Rectangle<float>(hdrGrid.getX() + i * colW, hdrGrid.getY(), colW, hdrGrid.getHeight());
        g.setColour((i % 2 == 0) ? kTextMuted : kTextMuted.withAlpha(0.6f));
        g.setFont(juce::Font(juce::FontOptions(9.5f)));
        g.drawText((i % 2 == 0) ? juce::String((i / 2) * 100) : "1/2", hc, juce::Justification::centred);
    }

    const float rowH = inner.getHeight() / 2.0f;
    auto row0 = inner.removeFromTop(rowH);
    auto row1 = inner;

    g.setColour(kTextMuted);
    g.setFont(juce::Font(juce::FontOptions(11.0f)));
    g.drawText("Bypass", row0.withWidth(labelW), juce::Justification::centredLeft);
    g.drawText("Scale",  row1.withWidth(labelW), juce::Justification::centredLeft);

    auto grid0 = row0.withTrimmedLeft(labelW);
    auto grid1 = row1.withTrimmedLeft(labelW);

    for (int i = 0; i < 24; ++i) {
        const uint8_t st = dsp.getCellState(i);
        const int off = dsp.getCentOffset(i);

        auto c0 = juce::Rectangle<float>(grid0.getX() + i * colW, grid0.getY(), colW, grid0.getHeight()).reduced(1.5f, 2.5f);
        const bool isBy = (st == arabtune::CELL_BYPASS);
        g.setColour(isBy ? kRed.withAlpha(0.55f) : kCellOff);
        g.fillRoundedRectangle(c0, 3.5f);
        g.setColour(isBy ? kRed : juce::Colour(0xff353c47));
        g.drawRoundedRectangle(c0, 3.5f, 1.0f);

        auto c1 = juce::Rectangle<float>(grid1.getX() + i * colW, grid1.getY(), colW, grid1.getHeight()).reduced(1.5f, 2.5f);
        const bool isSc = (st == arabtune::CELL_SCALE);
        g.setColour(isSc ? kBlue : kCellOff);
        g.fillRoundedRectangle(c1, 3.5f);
        g.setColour(isSc ? juce::Colour(0xff38bdf8) : juce::Colour(0xff353c47));
        g.drawRoundedRectangle(c1, 3.5f, 1.0f);

        if (isSc && off != 0) {
            g.setColour(juce::Colours::white);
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
    auto* rootMenu = scaleBox.getRootMenu();
    std::vector<juce::String> families;
    for (const auto& m : maqamat) {
        juce::String fam(m.family);
        if (std::find(families.begin(), families.end(), fam) == families.end()) {
            families.push_back(fam);
        }
    }
    for (const auto& fam : families) {
        juce::PopupMenu sub;
        for (int i = 0; i < static_cast<int>(maqamat.size()); ++i) {
            if (fam == maqamat[static_cast<size_t>(i)].family) {
                sub.addItem(i + 1, juce::String(maqamat[static_cast<size_t>(i)].en));
            }
        }
        rootMenu->addSubMenu(fam, sub);
    }

    addAndMakeVisible(rootLbl);
    addAndMakeVisible(rootBox);
    addAndMakeVisible(halfFlatBtn);
    addAndMakeVisible(tuningLbl);
    addAndMakeVisible(tuningSlider);
    tuningSlider.setSliderStyle(juce::Slider::IncDecButtons);
    tuningSlider.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 60, 24);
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
    l.setFont(juce::Font(juce::FontOptions(11.5f)));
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
    g.fillAll(kShellBg);

    // Top IO bar
    auto ioBar = getLocalBounds().reduced(12, 8).removeFromTop(42);
    g.setColour(kIoBarBg);
    g.fillRoundedRectangle(ioBar.toFloat(), 10.0f);
    g.setColour(kIoBarBorder);
    g.drawRoundedRectangle(ioBar.toFloat(), 10.0f, 1.0f);

    // Glowing blue dot + Brand on right
    g.setColour(kBlue);
    g.fillEllipse(static_cast<float>(ioBar.getRight() - 22), static_cast<float>(ioBar.getCentreY() - 4), 9.0f, 9.0f);
    g.setColour(kTextMain);
    g.setFont(juce::Font(juce::FontOptions(14.5f, juce::Font::bold)));
    g.drawText("AM Tuner V3", ioBar.getRight() - 140, ioBar.getY(), 110, ioBar.getHeight(), juce::Justification::centredRight);
    g.setColour(kTextMuted);
    g.setFont(juce::Font(juce::FontOptions(12.0f)));
    g.drawText("Ashraf M Prd", ioBar.getRight() - 310, ioBar.getY(), 160, ioBar.getHeight(), juce::Justification::centredRight);

    // Main plugin frame
    auto frame = getLocalBounds().reduced(12, 8).withTrimmedTop(50);
    juce::ColourGradient frameGrad(kFrameTop, frame.toFloat().getCentreX(), frame.toFloat().getY(),
                                   kFrameBot, frame.toFloat().getCentreX(), frame.toFloat().getBottom(), false);
    g.setGradientFill(frameGrad);
    g.fillRoundedRectangle(frame.toFloat(), 14.0f);
    g.setColour(kFrameBorder);
    g.drawRoundedRectangle(frame.toFloat(), 14.0f, 1.0f);

    auto inner = frame.reduced(12);
    inner.removeFromTop(144); // pitchDisplay
    inner.removeFromTop(10);

    // Row 2 metallic gray strip
    auto row2 = inner.removeFromTop(142).toFloat();
    juce::ColourGradient stripGrad(kStripTop, row2.getCentreX(), row2.getY(),
                                   kStripBot, row2.getCentreX(), row2.getBottom(), false);
    g.setGradientFill(stripGrad);
    g.fillRoundedRectangle(row2, 10.0f);
    g.setColour(kStripBorder);
    g.drawRoundedRectangle(row2, 10.0f, 1.0f);

    // Subtle vertical dividers in Row 2
    g.setColour(juce::Colour(0xff4a4d51));
    g.drawLine(row2.getX() + 105.0f, row2.getY() + 12.0f, row2.getX() + 105.0f, row2.getBottom() - 12.0f, 1.0f);
    g.drawLine(row2.getX() + 205.0f, row2.getY() + 12.0f, row2.getX() + 205.0f, row2.getBottom() - 12.0f, 1.0f);
    g.drawLine(row2.getX() + 305.0f, row2.getY() + 12.0f, row2.getX() + 305.0f, row2.getBottom() - 12.0f, 1.0f);
    g.drawLine(row2.getX() + 455.0f, row2.getY() + 12.0f, row2.getX() + 455.0f, row2.getBottom() - 12.0f, 1.0f);

    inner.removeFromTop(10);

    // Row 3 metallic gray sub-strip
    auto row3 = inner.removeFromTop(102).toFloat();
    juce::ColourGradient subGrad(kSubStripTop, row3.getCentreX(), row3.getY(),
                                 kSubStripBot, row3.getCentreX(), row3.getBottom(), false);
    g.setGradientFill(subGrad);
    g.fillRoundedRectangle(row3, 10.0f);
    g.setColour(kStripBorder);
    g.drawRoundedRectangle(row3, 10.0f, 1.0f);
}

void ArabTuneAudioProcessorEditor::resized() {
    auto ioBar = getLocalBounds().reduced(12, 8).removeFromTop(42).reduced(10, 7);
    bypassBtn.setBounds(ioBar.removeFromLeft(88));

    auto inner = getLocalBounds().reduced(12, 8).withTrimmedTop(50).reduced(12);
    pitchDisplay.setBounds(inner.removeFromTop(144));
    inner.removeFromTop(10);

    auto row2 = inner.removeFromTop(142).reduced(10, 10);
    auto layoutKnob = [](juce::Rectangle<int> box, juce::Label& lbl, juce::Slider& s) {
        lbl.setBounds(box.removeFromTop(16));
        s.setBounds(box.reduced(2));
    };

    layoutKnob(row2.removeFromLeft(95),  correctionLbl, correctionKnob);
    row2.removeFromLeft(6);
    layoutKnob(row2.removeFromLeft(95),  vibratoLbl,    vibratoKnob);
    row2.removeFromLeft(6);
    layoutKnob(row2.removeFromLeft(95),  retuneLbl,     retuneKnob);
    row2.removeFromLeft(14);

    auto midCol = row2.removeFromLeft(140);
    auto rootRow = midCol.removeFromTop(54);
    rootLbl.setBounds(rootRow.removeFromTop(16));
    rootBox.setBounds(rootRow.removeFromLeft(78).reduced(0, 4));
    halfFlatBtn.setBounds(rootRow.reduced(4, 4));

    midCol.removeFromTop(8);
    tuningLbl.setBounds(midCol.removeFromTop(16));
    tuningSlider.setBounds(midCol.removeFromTop(26));

    row2.removeFromLeft(16);
    auto rightCol = row2;
    scaleLbl.setBounds(rightCol.removeFromTop(16));
    keyboardStrip.setBounds(rightCol.removeFromTop(52));
    rightCol.removeFromTop(8);
    scaleBox.setBounds(rightCol.removeFromTop(28));

    inner.removeFromTop(10);
    auto row3 = inner.removeFromTop(102).reduced(14, 8);
    auto inCol = row3.removeFromLeft(160);
    inCol.removeFromTop(10);
    inputTypeLbl.setBounds(inCol.removeFromTop(18));
    inputTypeBox.setBounds(inCol.removeFromTop(28));

    row3.removeFromLeft(20);
    layoutKnob(row3.removeFromLeft(105), flexLbl,      flexKnob);
    row3.removeFromLeft(12);
    layoutKnob(row3.removeFromLeft(105), transposeLbl, transposeKnob);
    row3.removeFromLeft(14);
    formantBtn.setBounds(row3.removeFromLeft(105).reduced(6, 26));
    row3.removeFromLeft(14);
    layoutKnob(row3.removeFromLeft(105), throatLbl,    throatKnob);
    row3.removeFromLeft(14);
    lowLatencyBtn.setBounds(row3.removeFromLeft(115).reduced(6, 26));

    inner.removeFromTop(10);
    centsGrid.setBounds(inner);
}

juce::AudioProcessorEditor* ArabTuneAudioProcessor::createEditor() {
    return new ArabTuneAudioProcessorEditor(*this);
}
