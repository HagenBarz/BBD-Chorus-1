/*
  ==============================================================================

    BBD Chorus 1 | PluginEditor.h
    GUI im Stil des "Bulb Phaser"

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
class BBDChorus1LookAndFeel : public juce::LookAndFeel_V4
{
public:
    BBDChorus1LookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float startAngle, float endAngle,
                           juce::Slider&) override;

    void drawToggleButton (juce::Graphics&, juce::ToggleButton&,
                           bool shouldDrawButtonAsHighlighted,
                           bool shouldDrawButtonAsDown) override;
};

//==============================================================================
class BBDChorus1Editor : public juce::AudioProcessorEditor,
                         private juce::Timer
{
public:
    BBDChorus1Editor (BBDChorus1Processor&);
    ~BBDChorus1Editor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void updateModeAppearance (bool chorusActive);   // dimmt die gerade unwirksamen Regler

    class PeakLedComponent : public juce::Component
    {
    public:
        void setLevel (float newLevel) noexcept
        {
            const float clamped = juce::jlimit (0.0f, 1.0f, newLevel);
            if (std::abs (clamped - level) > 0.005f)
            {
                level = clamped;
                repaint();
            }
        }
        void paint (juce::Graphics& g) override;
    private:
        float level = 0.0f;
    };

    class VibratoRateLedComponent : public juce::Component
    {
    public:
        void setLevel (float newLevel) noexcept
        {
            const float clamped = juce::jlimit (0.0f, 1.0f, newLevel);
            if (std::abs (clamped - level) > 0.005f)
            {
                level = clamped;
                repaint();
            }
        }
        void paint (juce::Graphics& g) override;
    private:
        float level = 0.0f;
    };

    // Bypass-LED: gleichzeitig Button (leuchtet = Effekt aktiv)
    class BypassLedButton : public juce::Button
    {
    public:
        BypassLedButton() : juce::Button ("Bypass") { setClickingTogglesState (true); }
        void paintButton (juce::Graphics&, bool, bool) override;
    };

    static constexpr float designW  = 420.0f;
    static constexpr float designH  = 264.0f;
    static constexpr float minScale = 0.75f;
    static constexpr float maxScale = 5.00f;

    BBDChorus1Processor& processor;
    BBDChorus1LookAndFeel lnf;

    juce::Label titleLabel;

    // Drehregler
    juce::Slider levelSlider, chorusSlider, vibratoDepthSlider, vibratoRateSlider;
    juce::Label  levelLabel,  chorusLabel,  vibratoDepthLabel,  vibratoRateLabel;
    juce::Label  chorusGroupLabel, vibratoGroupLabel;   // zweite Beschriftungsreihe

    // Schalter (ersetzen die ComboBoxen)
    juce::ToggleButton modeButton, preampButton, outputButton;
    juce::Label        modeLabel,  preampLabel,  outputLabel;

    // LEDs
    PeakLedComponent        peakLed;
    VibratoRateLedComponent vibratoRateLed;
    juce::Label             peakLabel, rateLabel;
    BypassLedButton         bypassLed;
    juce::Label             bypassLabel;
    std::unique_ptr<juce::ParameterAttachment> bypassAttachment;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<SliderAttachment> levelAttachment, chorusAttachment,
                                      vibratoDepthAttachment, vibratoRateAttachment;
    std::unique_ptr<ButtonAttachment> modeAttachment, preampAttachment, outputAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BBDChorus1Editor)
};
