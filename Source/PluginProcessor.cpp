/*
  ==============================================================================

    BBD Chorus 1 | PluginProcessor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    constexpr double pi = juce::MathConstants<double>::pi;
}

// ============================================================================
// BBDChorus1Processor
// ============================================================================

BBDChorus1Processor::BBDChorus1Processor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor (BusesProperties()
#if ! JucePlugin_IsMidiEffect
#if ! JucePlugin_IsSynth
                      .withInput ("Input", juce::AudioChannelSet::stereo(), true)
#endif
                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
#endif
      ),
      parameters (*this, nullptr, "PARAMETERS",
                  {
                      std::make_unique<juce::AudioParameterChoice> ("mode", "Mode", juce::StringArray { "Vibrato", "Chorus" }, 0),
                      std::make_unique<juce::AudioParameterChoice> ("preampMode", "Preamp", juce::StringArray { "Low", "High" }, 0),
                      std::make_unique<juce::AudioParameterFloat> ("level", "Level", 0.0f, 1.0f, 0.5f),
                      std::make_unique<juce::AudioParameterFloat> ("chorusIntensity", "Chorus Intensity", 0.0f, 1.0f, 0.5f),
                      std::make_unique<juce::AudioParameterFloat> ("vibratoDepth", "Vibrato Depth", 0.0f, 1.0f, 0.5f),
                      std::make_unique<juce::AudioParameterFloat> ("vibratoRate", "Vibrato Rate", vibratoRateMinHz, vibratoRateMaxHz, 5.0f),
                      std::make_unique<juce::AudioParameterChoice> ("outputMode", "Output Mode", juce::StringArray { "Stereo", "Mono" }, 0),
                      std::make_unique<juce::AudioParameterBool> ("bypass", "Bypass", false)
                  })
#endif
{
    bypassParam          = dynamic_cast<juce::AudioParameterBool*> (parameters.getParameter ("bypass"));
    modeParam            = parameters.getRawParameterValue ("mode");
    preampModeParam      = parameters.getRawParameterValue ("preampMode");
    levelParam           = parameters.getRawParameterValue ("level");
    chorusIntensityParam = parameters.getRawParameterValue ("chorusIntensity");
    vibratoDepthParam    = parameters.getRawParameterValue ("vibratoDepth");
    vibratoRateParam     = parameters.getRawParameterValue ("vibratoRate");
    outputModeParam      = parameters.getRawParameterValue ("outputMode");
}

BBDChorus1Processor::~BBDChorus1Processor() = default;

const juce::String BBDChorus1Processor::getName() const { return "CE-1"; }
bool BBDChorus1Processor::acceptsMidi() const { return false; }
bool BBDChorus1Processor::producesMidi() const { return false; }
bool BBDChorus1Processor::isMidiEffect() const { return false; }
double BBDChorus1Processor::getTailLengthSeconds() const { return 0.015; }

int BBDChorus1Processor::getNumPrograms() { return 1; }
int BBDChorus1Processor::getCurrentProgram() { return 0; }
void BBDChorus1Processor::setCurrentProgram (int) {}
const juce::String BBDChorus1Processor::getProgramName (int) { return {}; }
void BBDChorus1Processor::changeProgramName (int, const juce::String&) {}

void BBDChorus1Processor::prepareToPlay (double sampleRate, int)
{
    sr = (sampleRate > 1000.0) ? sampleRate : 44100.0;
    chorusPhase = 0.0;
    vibratoPhase = 0.0;

    preamp.prepare (sr);
    inputFilter.prepare (sr);
    outputFilter.prepare (sr);
    bbd.prepare (sr);

    constexpr double smoothTimeSec = 0.015;
    levelSmoothed.reset (sr, smoothTimeSec);
    chorusIntensitySmoothed.reset (sr, smoothTimeSec);
    vibratoDepthSmoothed.reset (sr, smoothTimeSec);
    vibratoRateSmoothed.reset (sr, smoothTimeSec);

    levelSmoothed.setCurrentAndTargetValue (levelParam != nullptr ? levelParam->load() : 0.5f);
    chorusIntensitySmoothed.setCurrentAndTargetValue (chorusIntensityParam != nullptr ? chorusIntensityParam->load() : 0.5f);
    vibratoDepthSmoothed.setCurrentAndTargetValue (vibratoDepthParam != nullptr ? vibratoDepthParam->load() : 0.5f);
    vibratoRateSmoothed.setCurrentAndTargetValue (vibratoRateParam != nullptr ? static_cast<double> (vibratoRateParam->load()) : 5.0);

    lastMode = -1;
    modeSwitchSamplesRemaining = 0.0;
    modeSwitchTotalSamples = std::max (1.0, sr * 0.008); // 8 ms crossfade only when switching modes
    previousClockHz = 1.0 / (chorusClockPeriodCentreUs * 1.0e-6);

    peakLedSmoothed = 0.0f;
    peakLedLevel.store (0.0f, std::memory_order_relaxed);
    rateLedLevel.store (0.0f, std::memory_order_relaxed);
}

void BBDChorus1Processor::releaseResources() {}

void BBDChorus1Processor::reset()
{
    preamp.reset();
    inputFilter.reset();
    outputFilter.reset();
    bbd.reset();
    peakLedSmoothed = 0.0f;
    peakLedLevel.store (0.0f, std::memory_order_relaxed);
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool BBDChorus1Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto inLayout = layouts.getMainInputChannelSet();
    const auto outLayout = layouts.getMainOutputChannelSet();

    if (inLayout != juce::AudioChannelSet::mono() && inLayout != juce::AudioChannelSet::stereo())
        return false;

    if (outLayout != juce::AudioChannelSet::stereo())
        return false;

    return true;
}
#endif

void BBDChorus1Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    if (bypassParam != nullptr && bypassParam->get())
    {
        processBlockBypassed (buffer, midi);
        return;
    }

    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numInputs  = getTotalNumInputChannels();
    const int numOutputs = getTotalNumOutputChannels();

    for (int ch = numInputs; ch < numOutputs; ++ch)
        buffer.clear (ch, 0, numSamples);

    if (numSamples <= 0)
        return;

    float* outL = buffer.getWritePointer (0);
    float* outR = (numOutputs > 1) ? buffer.getWritePointer (1) : nullptr;
    const float* inL = buffer.getReadPointer (0);
    const float* inR = (numInputs > 1) ? buffer.getReadPointer (1) : inL;

    const int mode       = static_cast<int> (modeParam->load (std::memory_order_relaxed));
    const int preampMode = static_cast<int> (preampModeParam->load (std::memory_order_relaxed));
    const bool monoOutput = outputModeParam->load (std::memory_order_relaxed) > 0.5f;

    if (lastMode != -1 && mode != lastMode)
        modeSwitchSamplesRemaining = modeSwitchTotalSamples;
    lastMode = mode;

    levelSmoothed.setTargetValue (levelParam->load (std::memory_order_relaxed));
    chorusIntensitySmoothed.setTargetValue (chorusIntensityParam->load (std::memory_order_relaxed));
    vibratoDepthSmoothed.setTargetValue (vibratoDepthParam->load (std::memory_order_relaxed));
    vibratoRateSmoothed.setTargetValue (juce::jlimit (
        static_cast<double> (vibratoRateMinHz),
        static_cast<double> (vibratoRateMaxHz),
        static_cast<double> (vibratoRateParam->load (std::memory_order_relaxed))));

    float currentLfoLed = 0.0f;

    for (int n = 0; n < numSamples; ++n)
    {
        const float inputMono = 0.5f * (inL[n] + inR[n]);
        const float level = levelSmoothed.getNextValue();
        const float intensity = juce::jlimit (0.0f, 1.0f, chorusIntensitySmoothed.getNextValue());
        const float vibDepth = juce::jlimit (0.0f, 1.0f, vibratoDepthSmoothed.getNextValue());
        const double vibRate = vibratoRateSmoothed.getNextValue();

        // Advance both LFOs
        const double chorusRate = static_cast<double> (chorusRateMinHz)
                                + static_cast<double> (intensity)
                                    * static_cast<double> (chorusRateMaxHz - chorusRateMinHz);
        chorusPhase  = advancePhase (chorusPhase,  chorusRate / sr);
        vibratoPhase = advancePhase (vibratoPhase, vibRate / sr);

        // Preamp is upstream of both dry and wet paths
        const float preampOut = preamp.process (inputMono, level, preampMode);
        const float bbdInput  = inputFilter.process (preampOut);

        double clockHz = 0.0;

        if (mode == 1) // Chorus
        {
            const double lfo = triangleLfo (chorusPhase);

            // Symmetric, sharp-cornered triangle modulation in delay/clock-period
            // domain so rising and falling flanks have identical duration and slope.
            const double depthScale = 0.50 + 0.30 * static_cast<double> (intensity);
            const double modulation = depthScale * lfo;

            const double clockPeriodUs =
                chorusClockPeriodCentreUs - chorusClockPeriodHalfSpanUs * modulation;

            clockHz = 1.0 / (juce::jmax (1.5, clockPeriodUs) * 1.0e-6);
            currentLfoLed = static_cast<float> (0.5 * (lfo + 1.0));
        }
        else // Vibrato
        {
            const double lfo = sineLfo (vibratoPhase);

            // Symmetric delay modulation around vibratoBaseDelayMs (2.70 ms)
            const double depthMs = vibratoDepthMaxMs
                                 * static_cast<double> (vibratoDepthMultiplier)
                                 * static_cast<double> (vibDepth);
            const double delayMs = juce::jmax (0.60, vibratoBaseDelayMs + depthMs * lfo);

            clockHz = bbdStages / (bbdClockPhases * (delayMs * 0.001));
            currentLfoLed = static_cast<float> (0.5 * (lfo + 1.0));
        }

        // Only ramp clockHz during an explicit Chorus <-> Vibrato mode switch;
        // otherwise keep the LFO vertices 100% sharp and un-rounded.
        if (modeSwitchSamplesRemaining > 0.0)
        {
            const double alpha = modeSwitchSamplesRemaining / modeSwitchTotalSamples;
            clockHz = alpha * previousClockHz + (1.0 - alpha) * clockHz;
            modeSwitchSamplesRemaining -= 1.0;
        }
        previousClockHz = clockHz;

        const float bbdOut = bbd.process (bbdInput, clockHz);
        const float wet    = outputFilter.process (bbdOut);

        if (monoOutput)
        {
            const float mono = ((1.0f - monoDryWetBalance) * preampOut
                              + monoDryWetBalance * wet) * monoMixMakeupGain;
            outL[n] = mono;
            if (outR != nullptr)
                outR[n] = mono;
        }
        else
        {
            outL[n] = preampOut * stereoDryGain;
            if (outR != nullptr)
                outR[n] = wet * stereoWetGain;
        }
    }

    peakLedSmoothed = std::max (preamp.getPeakLevel(), peakLedSmoothed * 0.96f);
    peakLedLevel.store (juce::jlimit (0.0f, 1.0f, peakLedSmoothed), std::memory_order_relaxed);
    rateLedLevel.store (juce::jlimit (0.0f, 1.0f, currentLfoLed), std::memory_order_relaxed);
}

void BBDChorus1Processor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    // Authentic Boss CE-1 bypass: the signal always passes through the TA7136P
    // input preamp and LEVEL control (the famous CE-1 preamp tone), while the
    // BBD wet path is muted.
    const int numSamples = buffer.getNumSamples();
    const int numInputs  = getTotalNumInputChannels();
    const int numOutputs = getTotalNumOutputChannels();

    for (int ch = numInputs; ch < numOutputs; ++ch)
        buffer.clear (ch, 0, numSamples);

    if (numSamples <= 0)
        return;

    float* outL = buffer.getWritePointer (0);
    float* outR = (numOutputs > 1) ? buffer.getWritePointer (1) : nullptr;
    const float* inL = buffer.getReadPointer (0);
    const float* inR = (numInputs > 1) ? buffer.getReadPointer (1) : inL;

    const int preampMode = static_cast<int> (preampModeParam->load (std::memory_order_relaxed));
    levelSmoothed.setTargetValue (levelParam->load (std::memory_order_relaxed));

    for (int n = 0; n < numSamples; ++n)
    {
        const float inputMono = 0.5f * (inL[n] + inR[n]);
        const float level = levelSmoothed.getNextValue();
        const float preampOut = preamp.process (inputMono, level, preampMode) * stereoDryGain;

        outL[n] = preampOut;
        if (outR != nullptr)
            outR[n] = preampOut;
    }

    peakLedSmoothed = std::max (preamp.getPeakLevel(), peakLedSmoothed * 0.96f);
    peakLedLevel.store (juce::jlimit (0.0f, 1.0f, peakLedSmoothed), std::memory_order_relaxed);
    rateLedLevel.store (0.0f, std::memory_order_relaxed);
}

double BBDChorus1Processor::getChorusRateHz() const noexcept
{
    const float intensity = (chorusIntensityParam != nullptr)
                              ? chorusIntensityParam->load (std::memory_order_relaxed)
                              : 0.5f;
    return static_cast<double> (chorusRateMinHz)
         + static_cast<double> (juce::jlimit (0.0f, 1.0f, intensity))
             * static_cast<double> (chorusRateMaxHz - chorusRateMinHz);
}

double BBDChorus1Processor::advancePhase (double phase, double increment) noexcept
{
    phase += increment;
    phase -= std::floor (phase);
    return phase;
}

double BBDChorus1Processor::sineLfo (double phase) noexcept
{
    return std::sin (2.0 * pi * phase);
}

double BBDChorus1Processor::triangleLfo (double phase) noexcept
{
    // Strictly symmetric 50%/50% bipolar triangle (-1 at phase 0, +1 at 0.5, -1 at 1)
    // with subtle symmetric vertex sharpening so the turnaround corners stay crisp.
    const double tri = 1.0 - 4.0 * std::abs (phase - 0.5);
    return 0.80 * tri + 0.20 * tri * std::abs (tri);
}

juce::AudioProcessorEditor* BBDChorus1Processor::createEditor()
{
    return new BBDChorus1Editor (*this);
}

void BBDChorus1Processor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void BBDChorus1Processor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState && xmlState->hasTagName (parameters.state.getType()))
        parameters.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BBDChorus1Processor();
}
