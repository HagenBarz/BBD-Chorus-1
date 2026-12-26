/*
  ==============================================================================

    BBDChorus1Preamp.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

class BBDChorus1Preamp
{
public:
    void prepare (double sampleRate);
    void reset();

    // preampMode:
    // 0 = Low  -> standard instrument/line input
    // 1 = High -> +20 dB MIC/boost input stage
    float process (float input, float level, int preampMode) noexcept;

    float getPeakLevel() const noexcept { return peakEnvelope; }

private:
    double sr = 44100.0;

    float dcState = 0.0f;
    float hfState = 0.0f;
    float peakEnvelope = 0.0f;

    // Precomputed filter / envelope coefficients (updated in prepare)
    float dcCoeff = 0.0014f;
    float hfCoeff = 0.20f;
    float gainSmoothCoeff = 0.005f;
    float attackCoeff = 0.9f;
    float releaseCoeff = 0.999f;

    // Cached control state to avoid std::pow every sample and prevent clicks
    float lastLevel = -1.0f;
    int lastPreampMode = -1;
    float targetDriveGain = 0.0f;
    float currentDriveGain = 0.0f;
    float targetOutputTrim = 1.0f;
    float currentOutputTrim = 1.0f;

    // CE-1 preamp / Toshiba TA7136P-inspired constants
    // Calibrated so Level = 0.5 (12 o'clock) is unity gain (0 dB) in Low mode.
    static constexpr float inputGainMax = 2.05f;
    static constexpr float levelCurveExponent = 1.35f;

    // CE-1 HIGH / MIC mode adds +20 dB (10x) before the TA7136P op-amp stage,
    // while output trim keeps the final rail-limited signal within reasonable levels.
    static constexpr float micGain = 6.5f;
    static constexpr float micOutputTrim = 0.42f;

    static constexpr float opAmpHeadroom = 1.05f;
    static constexpr float opAmpDrive = 1.10f;
    static constexpr float diodeSoftness = 1.25f;
    static constexpr float asymmetry = 0.14f;

    static constexpr float dcCutoffHz = 12.0f;
    static constexpr float ta7136HfCutoffHz = 11500.0f;
    static constexpr float peakAttackMs = 0.35f;
    static constexpr float peakReleaseMs = 90.0f;

    float opAmpNonlinearity (float x) const noexcept;
};
