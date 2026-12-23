#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include <array>

class ArabTuneLookAndFeel : public juce::LookAndFeel_V4 {
public:
    ArabTuneLookAndFeel();
    void drawRotarySlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider&) override;
    void drawToggleButton(juce::Graphics&, juce::ToggleButton&,
                          bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
};

class PitchDisplayComponent : public juce::Component {
public:
    void setTelemetry(float inHz, float targetHz, float deltaCents, float inPk, float outPk, bool voiced);
    void paint(juce::Graphics&) override;

private:
    float inputHz = 0.0f, targetHz = 0.0f, deltaCents = 0.0f;
    float inPeak = 0.0f, outPeak = 0.0f;
    bool isVoiced = false;
    static juce::String freqToNoteLabel(float hz);
};

class KeyboardStripComponent : public juce::Component {
public:
    void updateScale(arabtune::ArabTuneDSP& dsp, int rootIndex, bool halfFlat);
    void paint(juce::Graphics&) override;

private:
    std::array<bool, 12> activeSemis{};
    std::array<bool, 12> quarterSemis{};
};

class CentsGridComponent : public juce::Component {
public:
    explicit CentsGridComponent(arabtune::ArabTuneDSP& dspRef);
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

private:
    arabtune::ArabTuneDSP& dsp;
    int hitTestCell(juce::Point<int> pos, int& outRow) const;
};

class ArabTuneAudioProcessorEditor : public juce::AudioProcessorEditor,
                                     private juce::Timer {
public:
    explicit ArabTuneAudioProcessorEditor(ArabTuneAudioProcessor&);
    ~ArabTuneAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupKnob(juce::Slider& s, juce::Label& l, const juce::String& text, const juce::String& suffix);

    ArabTuneAudioProcessor& audioProcessor;
    ArabTuneLookAndFeel laf;

    juce::ToggleButton bypassBtn{ "Bypass" };
    PitchDisplayComponent pitchDisplay;

    juce::Slider correctionKnob, vibratoKnob, retuneKnob;
    juce::Label correctionLbl, vibratoLbl, retuneLbl;

    juce::Label rootLbl{ {}, "Root Note" }, tuningLbl{ {}, "Tuning Hz" }, scaleLbl{ {}, "Scale / Maqam" };
    juce::ComboBox rootBox, scaleBox;
    juce::ToggleButton halfFlatBtn{ "1/2 b" };
    juce::Slider tuningSlider;
    KeyboardStripComponent keyboardStrip;

    juce::Label inputTypeLbl{ {}, "Input Type" };
    juce::ComboBox inputTypeBox;
    juce::Slider flexKnob, transposeKnob, throatKnob;
    juce::Label flexLbl, transposeLbl, throatLbl;
    juce::ToggleButton formantBtn{ "Formant" }, lowLatencyBtn{ "Low Latency" };

    CentsGridComponent centsGrid;

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using BtnAtt    = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<BtnAtt> bypassAtt, halfFlatAtt, formantAtt, lowLatencyAtt;
    std::unique_ptr<SliderAtt> correctionAtt, vibratoAtt, retuneAtt, tuningAtt, flexAtt, transposeAtt, throatAtt;
    std::unique_ptr<ComboAtt> rootAtt, scaleAtt, inputTypeAtt;

    int lastMaqamSeen = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ArabTuneAudioProcessorEditor)
};
