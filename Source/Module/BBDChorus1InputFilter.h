/*
  ==============================================================================

    BBDChorus1InputFilter.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

class BBDChorus1InputFilter
{
public:
    void prepare (double sampleRate);
    void reset();

    float process (float input) noexcept;

    // Shared pre-/de-emphasis parameters
    static constexpr float emphasisHz = 1150.0f;
    static constexpr float lowFrequencyGain = 0.42f;

private:
    double sr = 44100.0;

    // Pre-emphasis state
    float emphasisState = 0.0f;
    float emphasisCoeff = 0.85f;

    // Q5/Q6 active 2nd-order Sallen-Key anti-aliasing filter (TPT SVF)
    float svfIc1eq = 0.0f;
    float svfIc2eq = 0.0f;
    float svfA1 = 0.0f;
    float svfA2 = 0.0f;
    float svfA3 = 0.0f;

    static constexpr float antiAliasCutoffHz = 7800.0f;
    static constexpr float antiAliasQ        = 0.88f;
};
