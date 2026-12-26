/*
  ==============================================================================

    BBDChorus1InputFilter.cpp

  ==============================================================================
*/

#include "BBDChorus1InputFilter.h"
#include <cmath>

void BBDChorus1InputFilter::prepare (double sampleRate)
{
    sr = (sampleRate > 1000.0) ? sampleRate : 44100.0;
    const float fs = static_cast<float> (sr);
    const float pi = juce::MathConstants<float>::pi;

    emphasisCoeff = std::exp (-2.0f * pi * emphasisHz / fs);

    // Clamp cutoff safely below Nyquist for the TPT Sallen-Key stage
    const float safeCutoff = juce::jmin (antiAliasCutoffHz, 0.45f * fs);
    const float g = std::tan (pi * safeCutoff / fs);
    const float k = 1.0f / antiAliasQ;

    svfA1 = 1.0f / (1.0f + g * (g + k));
    svfA2 = g * svfA1;
    svfA3 = g * svfA2;

    reset();
}

void BBDChorus1InputFilter::reset()
{
    emphasisState = 0.0f;
    svfIc1eq = 0.0f;
    svfIc2eq = 0.0f;
}

float BBDChorus1InputFilter::process (float input) noexcept
{
    // 1. Pre-Emphasis: attenuates bass and emphasizes upper-mids/highs
    //    entering the MN3002 to preserve transient sparkle and SNR.
    emphasisState = (1.0f - emphasisCoeff) * input + emphasisCoeff * emphasisState;
    const float emphasized = input - (1.0f - lowFrequencyGain) * emphasisState;

    // 2. Active Q5/Q6 2nd-order Sallen-Key low-pass filter (TPT SVF).
    //    Unlike passive 1-pole cascades, the Q=0.88 knee stays completely
    //    open through the 3-6 kHz sparkle band before rolling off at 12 dB/oct.
    const float v3 = emphasized - svfIc2eq;
    const float v1 = svfA1 * svfIc1eq + svfA2 * v3;
    const float v2 = svfIc2eq + svfA2 * svfIc1eq + svfA3 * v3;
    svfIc1eq = 2.0f * v1 - svfIc1eq;
    svfIc2eq = 2.0f * v2 - svfIc2eq;

    return v2;
}
