/*
  ==============================================================================

    BBDChorus1Preamp.cpp

  ==============================================================================
*/

#include "BBDChorus1Preamp.h"
#include <cmath>

void BBDChorus1Preamp::prepare (double sampleRate)
{
    sr = (sampleRate > 1000.0) ? sampleRate : 44100.0;
    const float fs = static_cast<float> (sr);
    const float twoPi = 2.0f * juce::MathConstants<float>::pi;

    dcCoeff = 1.0f - std::exp (-twoPi * dcCutoffHz / fs);
    hfCoeff = std::exp (-twoPi * ta7136HfCutoffHz / fs);

    // ~5 ms smoothing time constant for click-free Level and Low/High switching
    gainSmoothCoeff = 1.0f - std::exp (-1.0f / (fs * 0.005f));

    attackCoeff  = std::exp (-1.0f / (fs * (peakAttackMs  * 0.001f)));
    releaseCoeff = std::exp (-1.0f / (fs * (peakReleaseMs * 0.001f)));

    reset();
}

void BBDChorus1Preamp::reset()
{
    dcState = 0.0f;
    hfState = 0.0f;
    peakEnvelope = 0.0f;
    lastLevel = -1.0f;
    lastPreampMode = -1;
    targetDriveGain = 0.0f;
    currentDriveGain = 0.0f;
    targetOutputTrim = 1.0f;
    currentOutputTrim = 1.0f;
}

float BBDChorus1Preamp::process (float input, float level, int preampMode) noexcept
{
    const float levelNorm = juce::jlimit (0.0f, 1.0f, level);

    // Only recompute std::pow when the parameter actually changes
    if (std::abs (levelNorm - lastLevel) > 1.0e-5f || preampMode != lastPreampMode)
    {
        const bool wasUninitialized = (lastPreampMode < 0);
        lastLevel = levelNorm;
        lastPreampMode = preampMode;

        const float curvedLevel = (levelNorm <= 0.0f)
                                    ? 0.0f
                                    : inputGainMax * std::pow (levelNorm, levelCurveExponent);

        const float modeBoost = (preampMode == 1) ? micGain : 1.0f;
        targetDriveGain  = curvedLevel * modeBoost * opAmpDrive;
        targetOutputTrim = (preampMode == 1) ? micOutputTrim : 1.0f;

        if (wasUninitialized)
        {
            currentDriveGain  = targetDriveGain;
            currentOutputTrim = targetOutputTrim;
        }
    }

    currentDriveGain  += gainSmoothCoeff * (targetDriveGain  - currentDriveGain);
    currentOutputTrim += gainSmoothCoeff * (targetOutputTrim - currentOutputTrim);

    // High-pass DC blocker before the non-linear TA7136P stage
    dcState += dcCoeff * (input - dcState);
    const float ac = input - dcState;

    if (currentDriveGain <= 1.0e-6f)
    {
        peakEnvelope *= releaseCoeff;
        hfState *= hfCoeff;
        return 0.0f;
    }

    // TA7136P op-amp saturation + characteristic warm HF roll-off
    const float driven = ac * currentDriveGain;
    const float saturated = opAmpNonlinearity (driven);

    hfState = (1.0f - hfCoeff) * saturated + hfCoeff * hfState;
    const float amplified = hfState * currentOutputTrim;

    // Peak detector observes the TA7136P rail saturation (before output trim)
    // so the PEAK LED lights up right as the op-amp starts clipping.
    const float magnitude = std::abs (saturated);
    if (magnitude > peakEnvelope)
        peakEnvelope = attackCoeff * peakEnvelope + (1.0f - attackCoeff) * magnitude;
    else
        peakEnvelope = releaseCoeff * peakEnvelope + (1.0f - releaseCoeff) * magnitude;

    return amplified;
}

float BBDChorus1Preamp::opAmpNonlinearity (float x) const noexcept
{
    // Asymmetric TA7136P rail & feedback-network soft saturation
    const float biased = x + asymmetry * x * x;
    const float shaped = std::tanh (biased / diodeSoftness);
    const float dcOffset = std::tanh (0.0f);
    return (shaped - dcOffset) * diodeSoftness * opAmpHeadroom;
}
