/*
  ==============================================================================

    BBDChorus1OutputFilter.cpp

  ==============================================================================
*/

#include "BBDChorus1OutputFilter.h"
#include "BBDChorus1InputFilter.h"
#include <cmath>

void BBDChorus1OutputFilter::prepare (double sampleRate)
{
    sr = (sampleRate > 1000.0) ? sampleRate : 44100.0;
    const float fs = static_cast<float> (sr);
    const float pi = juce::MathConstants<float>::pi;

    // Complementary de-emphasis pole restores low-end body
    const float deEmphasisHz = BBDChorus1InputFilter::emphasisHz
                             * BBDChorus1InputFilter::lowFrequencyGain;
    deEmphasisCoeff = std::exp (-2.0f * pi * deEmphasisHz / fs);

    // High-shelf air/sparkle emphasis above 2.4 kHz
    sparkleHighpassCoeff = std::exp (-2.0f * pi * sparkleShelfHz / fs);

    // Active Q9/Q10 Sallen-Key reconstruction filter (TPT SVF)
    const float safeCutoff = juce::jmin (reconCutoffHz, 0.45f * fs);
    const float g = std::tan (pi * safeCutoff / fs);
    const float k = 1.0f / reconQ;

    svfA1 = 1.0f / (1.0f + g * (g + k));
    svfA2 = g * svfA1;
    svfA3 = g * svfA2;

    reset();
}

void BBDChorus1OutputFilter::reset()
{
    deEmphasisState = 0.0f;
    sparkleHighpassState = 0.0f;
    svfIc1eq = 0.0f;
    svfIc2eq = 0.0f;
}

float BBDChorus1OutputFilter::process (float input) noexcept
{
    // 1. Complementary de-emphasis: restores warm bass attenuated before the BBD
    //    to exact unity (0 dB) combined with BBDChorus1InputFilter, plus 1.16x
    //    makeup for intrinsic BBD charge-transfer insertion loss.
    deEmphasisState = (1.0f - deEmphasisCoeff) * input + deEmphasisCoeff * deEmphasisState;
    constexpr float bassRestoreGain = (1.0f / BBDChorus1InputFilter::lowFrequencyGain) - 1.0f;
    constexpr float bbdInsertionMakeup = 1.16f;
    const float bassRestored = (input + bassRestoreGain * deEmphasisState) * bbdInsertionMakeup;

    // 2. Asymmetric pre/de-emphasis sparkle shelf: in the CE-1, the upper-mid
    //    and treble range (2.4 - 6 kHz) remains slightly boosted relative to
    //    a flat de-emphasis curve, giving the chorus its glassy chime.
    sparkleHighpassState = (1.0f - sparkleHighpassCoeff) * bassRestored
                         + sparkleHighpassCoeff * sparkleHighpassState;
    const float highShelfComponent = bassRestored - sparkleHighpassState;
    const float shaped = bassRestored + sparkleShelfGain * highShelfComponent;

    // 3. Active Q9/Q10 2nd-order Sallen-Key reconstruction filter (TPT SVF).
    //    Combining the 2-pole low-pass (v2) with a subtle resonant band-pass
    //    presence peak (v1) models the active transistor filter's lively
    //    upper-midrange resonance while cleanly filtering ultrasonic BBD artifacts.
    const float v3 = shaped - svfIc2eq;
    const float v1 = svfA1 * svfIc1eq + svfA2 * v3;
    const float v2 = svfIc2eq + svfA2 * svfIc1eq + svfA3 * v3;
    svfIc1eq = 2.0f * v1 - svfIc1eq;
    svfIc2eq = 2.0f * v2 - svfIc2eq;

    return v2 + sparkleBandGain * v1;
}
