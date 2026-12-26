/*
  ==============================================================================

    BBD_MN3002.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <vector>
#include <cstdint>

class BBD_MN3002
{
public:
    static constexpr double stages = 512.0;
    static constexpr double clockPhases = 2.0;

    void prepare (double sampleRate);
    void reset();

    float process (float input, double clockHz) noexcept;

private:
    double sr = 44100.0;
    float twoPiOverSr = 0.00014247585f;

    // 4096 samples (> 21 ms at 192 kHz) fits completely inside CPU L1 cache
    static constexpr int size = 1 << 12;
    static constexpr int mask = size - 1;
    int writeIndex = 0;
    std::vector<float> buffer;

    static constexpr float bbdSaturation = 0.32f;
    static constexpr float clockLeak     = 0.004f;
    static constexpr float noiseAmount   = 0.00035f;

    uint32_t noiseState = 0x7F4A7C15u;

    float softClip (float x, float amount) const noexcept;
    float noise() noexcept;
    float readFractional (double delaySamples) const noexcept;

    // Filter and envelope states
    float lossFilterState = 0.0f;
    float loadEnvelopeState = 0.0f;
    float jitterState = 0.0f;
    float loadEnvCoeff = 0.002f;
    float jitterFilterCoeff = 0.005f;

    // Discrete BBD clock sampling state
    float lastSampledInput = 0.0f;
    float prevSampledInput = 0.0f;
    double samplePhase = 0.0;

    // Charge-transfer compression & memory states
    float envelope = 0.0f;
    float transferMod = 0.0f;
    double feedthroughPhase = 0.0;
};
