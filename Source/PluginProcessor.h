/*
  ==============================================================================

    BBD Chorus 1 | PluginProcessor.h

  ==============================================================================
*/

/*
  ==============================================================================

  CE-1 DSP rebuilt from the original circuit topology.

  The DSP is deliberately split into the same functional blocks that matter
  for the CE-1 sound:
    input -> level -> TA7136-like preamp -> peak detector -> BBD -> LPF -> out

  This is a circuit-informed model, not a transistor-by-transistor SPICE
  simulation. Component values are represented by DSP-friendly parameters.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "Module/BBDChorus1InputFilter.h"
#include "Module/BBDChorus1Preamp.h"
#include "Module/BBD_MN3002.h"
#include "Module/BBDChorus1OutputFilter.h"
#include <atomic>
#include <cmath>

class BBDChorus1Processor : public juce::AudioProcessor
{
public:
    BBDChorus1Processor();
    ~BBDChorus1Processor() override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    // Bypass: JUCE-internal bypass parameter (used by host and GUI LED)
    using juce::AudioProcessor::processBlockBypassed;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParam; }

    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState parameters;

    // GUI reads these atomically to drive the simulated original PEAK and RATE LEDs.
    float getPeakLedLevel() const noexcept { return peakLedLevel.load (std::memory_order_relaxed); }
    float getRateLedLevel() const noexcept { return rateLedLevel.load (std::memory_order_relaxed); }

    // Current chorus LFO rate, exposed for the hardware-style rate indicator and tooltip.
    double getChorusRateHz() const noexcept;

    static constexpr float chorusRateMinHz  = 1.0f;
    static constexpr float chorusRateMaxHz  = 3.0f;
    static constexpr float vibratoRateMinHz = 1000.0f / 325.0f;
    static constexpr float vibratoRateMaxHz = 1000.0f / 90.0f;
    static constexpr float vibratoDepthMultiplier = 1.00f;

private:
    juce::AudioParameterBool* bypassParam = nullptr;

    // Cached raw parameter pointers (no string lookups on the audio thread)
    std::atomic<float>* modeParam            = nullptr;
    std::atomic<float>* preampModeParam      = nullptr;
    std::atomic<float>* levelParam           = nullptr;
    std::atomic<float>* chorusIntensityParam = nullptr;
    std::atomic<float>* vibratoDepthParam    = nullptr;
    std::atomic<float>* vibratoRateParam     = nullptr;
    std::atomic<float>* outputModeParam      = nullptr;

    // Parameter smoothers to prevent zipper noise
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> levelSmoothed;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> chorusIntensitySmoothed;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> vibratoDepthSmoothed;
    juce::SmoothedValue<double, juce::ValueSmoothingTypes::Linear> vibratoRateSmoothed;

    // Mode-switch crossfade state (only active right when switching Chorus <-> Vibrato,
    // so the Chorus LFO turnaround corners are never dulled by a continuous filter)
    int lastMode = -1;
    double modeSwitchSamplesRemaining = 0.0;
    double modeSwitchTotalSamples = 1.0;
    double previousClockHz = 95000.0;

    double sr = 44100.0;
    double chorusPhase = 0.0;
    double vibratoPhase = 0.0;

    BBDChorus1Preamp preamp;
    BBDChorus1InputFilter inputFilter;
    BBDChorus1OutputFilter outputFilter;
    BBD_MN3002 bbd;

    std::atomic<float> peakLedLevel { 0.0f };
    std::atomic<float> rateLedLevel { 0.0f };
    float peakLedSmoothed = 0.0f;

    // ------------------------------------------------------------------------
    // CE-1 modulation calibration.
    // The original CE-1 uses an asymmetric triangle/sawtooth-like LFO driving
    // the MN3002 clock generator in Chorus mode, and a sine LFO in Vibrato mode.
    // ------------------------------------------------------------------------
    static constexpr double bbdStages      = BBD_MN3002::stages;
    static constexpr double bbdClockPhases = BBD_MN3002::clockPhases;

    static constexpr double chorusDelayMinMs = 1.40;
    static constexpr double chorusDelayMaxMs = 3.70;

    static constexpr double chorusClockPeriodCentreUs   = 1.0e6 * bbdClockPhases * (0.5 * (chorusDelayMinMs + chorusDelayMaxMs) * 0.001) / bbdStages;
    static constexpr double chorusClockPeriodHalfSpanUs = 1.0e6 * bbdClockPhases * (0.5 * (chorusDelayMaxMs - chorusDelayMinMs) * 0.001) / bbdStages;

    static constexpr double vibratoBaseDelayMs = 2.70;
    static constexpr double vibratoDepthMaxMs  = 1.35; // +/- 1.35 ms symmetric around 2.70 ms
    static constexpr float monoDryWetBalance   = 0.50f;
    static constexpr float monoMixMakeupGain   = 1.22f; // compensates ~1.8 dB comb/phase cancellation loss

    // Fixed stereo output trims (unity dry, matched wet)
    static constexpr float stereoDryGain = 1.00f;
    static constexpr float stereoWetGain = 1.05f;

    static double advancePhase (double phase, double increment) noexcept;
    static double sineLfo (double phase) noexcept;
    static double triangleLfo (double phase) noexcept;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BBDChorus1Processor)
};
