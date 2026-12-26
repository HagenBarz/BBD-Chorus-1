/*
  ==============================================================================

    BBDChorus1OutputFilter.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

class BBDChorus1OutputFilter
{
public:
    void prepare (double sampleRate);
    void reset();

    float process (float input) noexcept;

private:
    double sr = 44100.0;

    // De-emphasis & sparkle shelf states
    float deEmphasisState = 0.0f;
    float sparkleHighpassState = 0.0f;

    float deEmphasisCoeff = 0.85f;
    float sparkleHighpassCoeff = 0.65f;

    // CE-1 Q9/Q10 active 2nd-order Sallen-Key reconstruction filter (TPT SVF)
    float svfIc1eq = 0.0f;
    float svfIc2eq = 0.0f;
    float svfA1 = 0.0f;
    float svfA2 = 0.0f;
    float svfA3 = 0.0f;

    // Underdamped active reconstruction filter creates the classic CE-1
    // upper-mid/treble chime (~3.5-5.5 kHz) before steep anti-imaging cutoff
    static constexpr float reconCutoffHz = 6600.0f;
    static constexpr float reconQ        = 1.05f;
    static constexpr float sparkleBandGain = 0.32f;
    static constexpr float sparkleShelfHz  = 2400.0f;
    static constexpr float sparkleShelfGain = 0.38f;
};
