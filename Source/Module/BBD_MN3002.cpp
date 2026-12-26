/*
  ==============================================================================

    BBD_MN3002.cpp

  ==============================================================================
*/

#include "BBD_MN3002.h"
#include <cmath>
#include <algorithm>

void BBD_MN3002::prepare (double sampleRate)
{
    sr = (sampleRate > 1000.0) ? sampleRate : 44100.0;
    const float fs = static_cast<float> (sr);
    twoPiOverSr = 2.0f * juce::MathConstants<float>::pi / fs;

    // ~15 Hz envelope follower for subtle signal-dependent clock loading
    loadEnvCoeff = 1.0f - std::exp (-twoPiOverSr * 15.0f);

    // ~35 Hz low-pass filter for organic analog BBD clock phase drift
    jitterFilterCoeff = 1.0f - std::exp (-twoPiOverSr * 35.0f);

    buffer.assign (static_cast<std::size_t> (size), 0.0f);
    reset();
}

void BBD_MN3002::reset()
{
    std::fill (buffer.begin(), buffer.end(), 0.0f);
    writeIndex = 0;
    noiseState = 0x7F4A7C15u;
    samplePhase = 0.0;
    lastSampledInput = 0.0f;
    prevSampledInput = 0.0f;
    lossFilterState = 0.0f;
    loadEnvelopeState = 0.0f;
    jitterState = 0.0f;
    envelope = 0.0f;
    transferMod = 0.0f;
    feedthroughPhase = 0.0;
}

float BBD_MN3002::softClip (float x, float amount) const noexcept
{
    // Asymmetric BBD charge-bucket saturation curve
    if (x >= 0.0f)
        return x / (1.0f + amount * x);

    return x / (1.0f + amount * 1.35f * (-x));
}

float BBD_MN3002::noise() noexcept
{
    // Deterministic Xorshift32 PRNG internal to the BBD model
    noiseState ^= noiseState << 13;
    noiseState ^= noiseState >> 17;
    noiseState ^= noiseState << 5;
    return (static_cast<float> (noiseState & 0x00FFFFFFu) / 8388607.5f) - 1.0f;
}

float BBD_MN3002::readFractional (double delaySamples) const noexcept
{
    const double clampedDelay = juce::jlimit (2.0, static_cast<double> (size - 4), delaySamples);
    const double readPos = static_cast<double> (writeIndex) - clampedDelay;
    const int i1 = static_cast<int> (std::floor (readPos));
    const float frac = static_cast<float> (readPos - static_cast<double> (i1));

    const float y0 = buffer[static_cast<std::size_t> ((i1 - 1) & mask)];
    const float y1 = buffer[static_cast<std::size_t> (i1 & mask)];
    const float y2 = buffer[static_cast<std::size_t> ((i1 + 1) & mask)];
    const float y3 = buffer[static_cast<std::size_t> ((i1 + 2) & mask)];

    // 4-point Hermite interpolation
    const float c0 = y1;
    const float c1 = 0.5f * (y2 - y0);
    const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
    const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);

    return ((c3 * frac + c2) * frac + c1) * frac + c0;
}

float BBD_MN3002::process (float input, double clockHz) noexcept
{
    const double safeClockHz = juce::jlimit (10000.0, 200000.0, clockHz);

    // ------------------------------------------------------------------------
    // 1. SMOOTHED SIGNAL-DEPENDENT CLOCK LOADING
    // Low-pass filtered envelope avoids audio-rate FM distortion while
    // retaining subtle power-rail sag on strong transients.
    // ------------------------------------------------------------------------
    loadEnvelopeState += loadEnvCoeff * (std::abs (input) - loadEnvelopeState);
    const double signalDependentSag =
         static_cast<double> (juce::jlimit (0.0f, 0.004f, loadEnvelopeState * 0.003f));
    const double clockWithJitter = safeClockHz * (1.0 - signalDependentSag);

    // ------------------------------------------------------------------------
    // 2. DELAY TIME
    // MN3002 has 512 stages driven by a 2-phase clock (256 buckets active):
    //   delayTimeSec = stages / (clockPhases * clockHz) = 256 / clockHz
    // ------------------------------------------------------------------------
    const double delayTimeSec = stages / (clockPhases * clockWithJitter);
    const double delaySamples = delayTimeSec * sr;

    // ------------------------------------------------------------------------
    // 3. DISCRETE BBD SAMPLE-AND-HOLD
    // One charge packet enters per clock cycle (clockWithJitter).
    // When clockWithJitter < sr (e.g. high host sample rates or very slow
    // clocks), sub-sample transition weighting suppresses harsh grid aliasing.
    // ------------------------------------------------------------------------
    const double ticksPerSample = clockWithJitter / sr;
    float sampled = input;

    if (ticksPerSample < 1.0)
    {
        samplePhase += ticksPerSample;
        if (samplePhase >= 1.0)
        {
            samplePhase -= std::floor (samplePhase);
            prevSampledInput = lastSampledInput;
            lastSampledInput = input;
        }
        const float blend = juce::jlimit (0.0f, 1.0f, static_cast<float> (samplePhase / ticksPerSample));
        sampled = prevSampledInput + blend * (lastSampledInput - prevSampledInput);
    }
    else
    {
        lastSampledInput = input;
        prevSampledInput = input;
    }

    // ------------------------------------------------------------------------
    // 4. CLOCK NORMALIZATION (0.0 = fastest clock / shortest delay,
    //                         1.0 = slowest clock / longest delay)
    // ------------------------------------------------------------------------
    const float clockNorm = juce::jlimit (0.0f, 1.0f,
        static_cast<float> ((200000.0 - clockWithJitter) / 160000.0));

    // ------------------------------------------------------------------------
    // 5. DISTRIBUTED MULTI-STAGE SATURATION
    // Approximates cumulative charge-handling non-linearity across the 512 stages.
    // ------------------------------------------------------------------------
    const float dynamicSaturation = bbdSaturation * (0.95f + 0.45f * clockNorm);

    float driven = softClip (sampled, dynamicSaturation);
    driven = softClip (driven, dynamicSaturation * 0.50f);
    driven = softClip (driven, dynamicSaturation * 0.25f);

    // Subtle 3rd-harmonic grit proportional to delay length
    driven += driven * driven * driven * (0.025f * clockNorm);

    // ------------------------------------------------------------------------
    // 6. CHARGE-HEADROOM COMPRESSION
    // ------------------------------------------------------------------------
    envelope = 0.993f * envelope + 0.007f * std::abs (driven);
    driven *= 1.0f / (1.0f + 0.50f * envelope);

    // ------------------------------------------------------------------------
    // 7. WRITE TO DELAY LINE
    // ------------------------------------------------------------------------
    buffer[static_cast<std::size_t> (writeIndex)] = driven;

    // ------------------------------------------------------------------------
    // 8. FRACTIONAL DELAY + LOW-PASS FILTERED ANALOG CLOCK DRIFT
    // Low-pass filtering the noise prevents white-noise phase-modulation hiss.
    // ------------------------------------------------------------------------
    jitterState += jitterFilterCoeff * (noise() - jitterState);
    const double analogDriftSamples = static_cast<double> (jitterState) * 0.04 * (0.5 + 0.5 * static_cast<double> (clockNorm));
    float delayed = readFractional (delaySamples + analogDriftSamples);

    // ------------------------------------------------------------------------
    // 9. CHARGE-TRANSFER MODULATION & BUCKET MEMORY
    // ------------------------------------------------------------------------
    const float signalEnergy = std::abs (delayed);
    transferMod = 0.92f * transferMod + 0.08f * signalEnergy;

    const float transferVariation = 1.0f
        - 0.10f * transferMod
        - 0.04f * clockNorm;

    delayed *= juce::jlimit (0.78f, 1.0f, transferVariation);
    delayed *= (1.0f - 0.05f * transferMod * transferMod);

    // ------------------------------------------------------------------------
    // 10. DELAY-TIME DEPENDENT CHARGE LEAKAGE LOSS
    // Longer residence time in the 512 capacitors causes greater charge leakage.
    // ------------------------------------------------------------------------
    const float delayMs = static_cast<float> (delayTimeSec * 1000.0);
    const float leakageLoss = juce::jlimit (0.02f, 0.18f, delayMs * 0.028f);
    delayed *= (1.0f - leakageLoss);

    // ------------------------------------------------------------------------
    // 11. CLOCK-DEPENDENT CHARGE-TRANSFER LOW-PASS FILTER
    // Cutoff scales with clock rate; uses a fast Padé/bilinear coefficient
    // approximation to avoid calling std::exp every sample.
    // ------------------------------------------------------------------------
    const float cutoffHz = juce::jmap (juce::jlimit (1.1f, 5.5f, delayMs), 1.1f, 5.5f, 14500.0f, 6800.0f);
    const float omega = twoPiOverSr * cutoffHz;
    const float alpha = omega / (1.0f + omega);

    lossFilterState += alpha * (delayed - lossFilterState);
    delayed = lossFilterState;

    // ------------------------------------------------------------------------
    // 12. ASYMMETRIC EVEN-HARMONIC WARMTH
    // ------------------------------------------------------------------------
    const float even = delayed * std::abs (delayed) * 0.065f;
    delayed += even;

    // ------------------------------------------------------------------------
    // 13. ANALOG BBD NOISE FLOOR & BAND-LIMITED CLOCK FEEDTHROUGH
    // Clock feedthrough is only generated when below Nyquist to avoid aliasing.
    // ------------------------------------------------------------------------
    delayed += noise() * noiseAmount;

    if (safeClockHz < 0.45 * sr)
    {
        feedthroughPhase += safeClockHz / sr;
        feedthroughPhase -= std::floor (feedthroughPhase);

        const float nyquistFade = static_cast<float> (1.0 - (safeClockHz / (0.45 * sr)));
        const float clockCarrier = std::sin (2.0f * juce::MathConstants<float>::pi
                                             * static_cast<float> (feedthroughPhase));
        delayed += clockCarrier * (clockLeak * 0.15f * nyquistFade);
    }

    // ------------------------------------------------------------------------
    // 14. ADVANCE RING BUFFER
    // ------------------------------------------------------------------------
    writeIndex = (writeIndex + 1) & mask;

    return delayed;
}
