#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "AI/DelayKnowledgeProfiles.h"

namespace
{
    constexpr const char* divisionNames[] = {
        "1/1", "1/2", "1/2D", "1/2T", "1/4", "1/4D", "1/4T",
        "1/8", "1/8D", "1/8T", "1/16", "1/16D", "1/16T", "1/32", "Free"
    };

    constexpr std::array<double, 15> quarterNotesPerDelay {
        4.0, 2.0, 3.0, 4.0 / 3.0, 1.0, 1.5, 2.0 / 3.0,
        0.5, 0.75, 1.0 / 3.0, 0.25, 0.375, 1.0 / 6.0, 0.125, 0.0
    };

    juce::StringArray makeDivisionList()
    {
        juce::StringArray result;
        for (const auto* name : divisionNames)
            result.add (name);
        return result;
    }

    std::unique_ptr<juce::AudioParameterFloat> makeFloat (const juce::String& id,
                                                           const juce::String& name,
                                                           float minimum, float maximum,
                                                           float initial,
                                                           const juce::String& unit = {})
    {
        auto range = juce::NormalisableRange<float> (minimum, maximum);
        return std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name, range, initial,
            juce::AudioParameterFloatAttributes().withLabel (unit));
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout SimkashVocalDelayAudioProcessor::createParameterLayout()
{
    using APF = juce::AudioParameterFloat;
    using APB = juce::AudioParameterBool;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "delayTime", 1 }, "Time", makeDivisionList(), 6));
    layout.add (makeFloat ("freeMs", "Free Time", 1.0f, 2000.0f, 500.0f, "ms"));
    layout.add (makeFloat ("feedback", "Feedback", 0.0f, 95.0f, 35.0f, "%"));
    layout.add (makeFloat ("delayMix", "Mix", 0.0f, 100.0f, 100.0f, "%"));
    layout.add (makeFloat ("tone", "Tone", 0.0f, 100.0f, 50.0f, "%"));
    layout.add (makeFloat ("hp", "HP", 20.0f, 2000.0f, 20.0f, "Hz"));
    layout.add (makeFloat ("lp", "LP", 1000.0f, 20000.0f, 20000.0f, "Hz"));

    layout.add (makeFloat ("modRate", "Modulation Rate", 0.05f, 8.0f, 0.5f, "Hz"));
    layout.add (makeFloat ("modDepth", "Modulation Depth", 0.0f, 100.0f, 50.0f, "%"));
    layout.add (makeFloat ("modMix", "Modulation Mix", 0.0f, 100.0f, 100.0f, "%"));

    const std::array<float, 6> defaultFrequencies { 55.0f, 140.0f, 450.0f, 1800.0f, 6000.0f, 14000.0f };
    for (int band = 0; band < 6; ++band)
    {
        const auto suffix = juce::String (band + 1);
        auto freq = std::make_unique<APF> (juce::ParameterID { "eqFreq" + suffix, 1 },
            "EQ " + suffix + " Frequency",
            juce::NormalisableRange<float> (20.0f, 20000.0f, 0.0f, 0.25f), defaultFrequencies[(size_t) band]);
        layout.add (std::move (freq));
        layout.add (makeFloat ("eqGain" + suffix, "EQ " + suffix + " Gain", -12.0f, 12.0f, 0.0f, "dB"));
        layout.add (makeFloat ("eqQ" + suffix, "EQ " + suffix + " Q", 0.1f, 10.0f, 0.8f));
        layout.add (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { "eqType" + suffix, 1 }, "EQ " + suffix + " Type",
            juce::StringArray { "Bell", "Low Shelf", "High Shelf", "Notch", "High Pass", "Low Pass" }, 0));
    }

    layout.add (makeFloat ("analog", "Analog", 0.0f, 100.0f, 25.0f, "%"));
    layout.add (makeFloat ("output", "Output", -24.0f, 12.0f, 0.0f, "dB"));
    layout.add (makeFloat ("manualBpm", "Manual BPM", 40.0f, 240.0f, 120.0f, "BPM"));
    layout.add (std::make_unique<APB> (juce::ParameterID { "tempoMatch", 1 }, "Tempo Match", true));
    layout.add (std::make_unique<APB> (juce::ParameterID { "multiBandView", 1 }, "Multi Band View", false));
    return layout;
}

SimkashVocalDelayAudioProcessor::SimkashVocalDelayAudioProcessor()
    : AudioProcessor (BusesProperties()
        .withInput  ("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "SIMKASH_STATE", createParameterLayout())
{
}

bool SimkashVocalDelayAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto input = layouts.getMainInputChannelSet();
    const auto output = layouts.getMainOutputChannelSet();
    if (input != output)
        return false;
    return input == juce::AudioChannelSet::mono() || input == juce::AudioChannelSet::stereo();
}

void SimkashVocalDelayAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused (samplesPerBlock);
    currentSampleRate = juce::jmax (sampleRate, 8000.0);
    delayBufferLength = (int) std::ceil (currentSampleRate * 10.0) + 4;
    delayBuffer.assign (2, std::vector<float> ((size_t) delayBufferLength, 0.0f));
    writePosition = 0;
    lfoPhase = 0.0;

    mixSmoother.reset (currentSampleRate, 0.025);
    feedbackSmoother.reset (currentSampleRate, 0.025);
    outputSmoother.reset (currentSampleRate, 0.025);
    mixSmoother.setCurrentAndTargetValue (readParameter (parameters, "delayMix") / 100.0f);
    feedbackSmoother.setCurrentAndTargetValue (readParameter (parameters, "feedback") / 100.0f);
    outputSmoother.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (readParameter (parameters, "output")));

    for (auto& channel : eqFilters)
        for (auto& filter : channel)
            filter.reset();
    delayHpPreviousInput.fill (0.0);
    hpPreviousOutput.fill (0.0);
    meterPreviousInput.fill (0.0);
    lpPreviousOutput.fill (0.0);
}

void SimkashVocalDelayAudioProcessor::releaseResources()
{
    delayBuffer.clear();
    delayBufferLength = 0;
}

float SimkashVocalDelayAudioProcessor::readParameter (const juce::AudioProcessorValueTreeState& state,
                                                       const juce::String& id) noexcept
{
    if (const auto* value = state.getRawParameterValue (id))
        return value->load();
    return 0.0f;
}

void SimkashVocalDelayAudioProcessor::setParameterFromUi (const juce::String& id, float value)
{
    if (auto* parameter = parameters.getParameter (id))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}

double SimkashVocalDelayAudioProcessor::getDelayQuarterNotes (int divisionIndex) const noexcept
{
    return quarterNotesPerDelay[(size_t) juce::jlimit (0, 14, divisionIndex)];
}

void SimkashVocalDelayAudioProcessor::Biquad::setPeak (double sampleRate, double frequency,
                                                        double q, double gainDb) noexcept
{
    const auto f = juce::jlimit (20.0, sampleRate * 0.45, frequency);
    const auto quality = juce::jlimit (0.1, 10.0, q);
    const auto amplitude = std::pow (10.0, gainDb / 40.0);
    const auto omega = juce::MathConstants<double>::twoPi * f / sampleRate;
    const auto cosine = std::cos (omega);
    const auto alpha = std::sin (omega) / (2.0 * quality);
    const auto a0 = 1.0 + alpha / amplitude;
    b0 = (1.0 + alpha * amplitude) / a0;
    b1 = (-2.0 * cosine) / a0;
    b2 = (1.0 - alpha * amplitude) / a0;
    a1 = (-2.0 * cosine) / a0;
    a2 = (1.0 - alpha / amplitude) / a0;
}

void SimkashVocalDelayAudioProcessor::Biquad::setFilter (double sampleRate, double frequency,
                                                         double q, double gainDb, int type) noexcept
{
    const auto f = juce::jlimit (20.0, sampleRate * 0.45, frequency);
    const auto quality = juce::jlimit (0.1, 10.0, q);
    const auto omega = juce::MathConstants<double>::twoPi * f / sampleRate;
    const auto cosine = std::cos (omega);
    const auto sine = std::sin (omega);
    const auto alpha = sine / (2.0 * quality);
    const auto amplitude = std::pow (10.0, gainDb / 40.0);
    double a0 = 1.0, n0 = 1.0, n1 = 0.0, n2 = 0.0, d1 = 0.0, d2 = 0.0;

    switch (type)
    {
        case 1: // Low shelf, RBJ cookbook form (slope = 1)
        {
            const auto beta = 2.0 * std::sqrt (amplitude) * alpha;
            n0 = amplitude * ((amplitude + 1.0) - (amplitude - 1.0) * cosine + beta);
            n1 = 2.0 * amplitude * ((amplitude - 1.0) - (amplitude + 1.0) * cosine);
            n2 = amplitude * ((amplitude + 1.0) - (amplitude - 1.0) * cosine - beta);
            a0 = (amplitude + 1.0) + (amplitude - 1.0) * cosine + beta;
            d1 = -2.0 * ((amplitude - 1.0) + (amplitude + 1.0) * cosine);
            d2 = (amplitude + 1.0) + (amplitude - 1.0) * cosine - beta;
            break;
        }
        case 2: // High shelf
        {
            const auto beta = 2.0 * std::sqrt (amplitude) * alpha;
            n0 = amplitude * ((amplitude + 1.0) + (amplitude - 1.0) * cosine + beta);
            n1 = -2.0 * amplitude * ((amplitude - 1.0) + (amplitude + 1.0) * cosine);
            n2 = amplitude * ((amplitude + 1.0) + (amplitude - 1.0) * cosine - beta);
            a0 = (amplitude + 1.0) - (amplitude - 1.0) * cosine + beta;
            d1 = 2.0 * ((amplitude - 1.0) - (amplitude + 1.0) * cosine);
            d2 = (amplitude + 1.0) - (amplitude - 1.0) * cosine - beta;
            break;
        }
        case 3: // Notch
            n0 = 1.0; n1 = -2.0 * cosine; n2 = 1.0;
            a0 = 1.0 + alpha; d1 = -2.0 * cosine; d2 = 1.0 - alpha;
            break;
        case 4: // High-pass
            n0 = (1.0 + cosine) * 0.5; n1 = -(1.0 + cosine); n2 = (1.0 + cosine) * 0.5;
            a0 = 1.0 + alpha; d1 = -2.0 * cosine; d2 = 1.0 - alpha;
            break;
        case 5: // Low-pass
            n0 = (1.0 - cosine) * 0.5; n1 = 1.0 - cosine; n2 = (1.0 - cosine) * 0.5;
            a0 = 1.0 + alpha; d1 = -2.0 * cosine; d2 = 1.0 - alpha;
            break;
        default: // Bell
            n0 = 1.0 + alpha * amplitude; n1 = -2.0 * cosine; n2 = 1.0 - alpha * amplitude;
            a0 = 1.0 + alpha / amplitude; d1 = -2.0 * cosine; d2 = 1.0 - alpha / amplitude;
            break;
    }

    b0 = n0 / a0;
    b1 = n1 / a0;
    b2 = n2 / a0;
    a1 = d1 / a0;
    a2 = d2 / a0;
}

float SimkashVocalDelayAudioProcessor::Biquad::process (float input) noexcept
{
    const auto output = b0 * input + z1;
    z1 = b1 * input - a1 * output + z2;
    z2 = b2 * input - a2 * output;
    return (float) output;
}

void SimkashVocalDelayAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ignoreUnused (midi);
    juce::ScopedNoDenormals noDenormals;

    const auto inputChannels = getTotalNumInputChannels();
    const auto outputChannels = getTotalNumOutputChannels();
    for (int channel = inputChannels; channel < outputChannels; ++channel)
        buffer.clear (channel, 0, buffer.getNumSamples());

    if (delayBufferLength <= 0 || inputChannels <= 0)
        return;

    double hostBpm = readParameter (parameters, "manualBpm");
    if (readParameter (parameters, "tempoMatch") >= 0.5f)
    {
        if (auto* playHead = getPlayHead())
        {
            const auto position = playHead->getPosition();
            if (position.hasValue())
            {
                const auto bpm = position->getBpm();
                if (bpm.hasValue() && *bpm > 0.0)
                    hostBpm = *bpm;
            }
        }
    }
    hostBpm = juce::jlimit (20.0, 400.0, hostBpm);
    effectiveBpm.store (hostBpm);

    const auto division = (int) readParameter (parameters, "delayTime");
    const auto freeMs = readParameter (parameters, "freeMs");
    const auto baseDelaySamples = division == 14
        ? (double) freeMs * 0.001 * currentSampleRate
        : (60.0 / hostBpm) * getDelayQuarterNotes (division) * currentSampleRate;

    const auto hpFrequency = readParameter (parameters, "hp");
    const auto lpFrequency = readParameter (parameters, "lp");
    const auto tone = readParameter (parameters, "tone") / 100.0f;
    const auto toneCutoff = 1200.0 * std::pow (16.0, (double) tone);
    const auto hpPole = std::exp (-juce::MathConstants<double>::twoPi * hpFrequency / currentSampleRate);
    const auto lpAlpha = 1.0 - std::exp (-juce::MathConstants<double>::twoPi * juce::jmin (lpFrequency, toneCutoff) / currentSampleRate);

    const auto modRate = readParameter (parameters, "modRate");
    const auto modDepth = readParameter (parameters, "modDepth") / 100.0f;
    const auto modMix = readParameter (parameters, "modMix") / 100.0f;
    const auto analog = readParameter (parameters, "analog") / 100.0f;

    mixSmoother.setTargetValue (readParameter (parameters, "delayMix") / 100.0f);
    feedbackSmoother.setTargetValue (readParameter (parameters, "feedback") / 100.0f);
    outputSmoother.setTargetValue (juce::Decibels::decibelsToGain (readParameter (parameters, "output")));

    for (int band = 0; band < 6; ++band)
    {
        const auto suffix = juce::String (band + 1);
        const auto frequency = readParameter (parameters, "eqFreq" + suffix);
        const auto gain = readParameter (parameters, "eqGain" + suffix);
        const auto q = readParameter (parameters, "eqQ" + suffix);
        const auto type = (int) readParameter (parameters, "eqType" + suffix);
        for (int channel = 0; channel < juce::jmin (inputChannels, 2); ++channel)
            eqFilters[(size_t) channel][(size_t) band].setFilter (currentSampleRate, frequency, q, gain, type);
    }

    double sumSquares = 0.0;
    double differenceSquares = 0.0;
    float peak = 0.0f;
    const auto numSamples = buffer.getNumSamples();

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const auto lfo = std::sin (lfoPhase);
        const auto modulationSamples = lfo * (double) modDepth * (double) modMix * 0.00008 * currentSampleRate;
        const auto delaySamples = juce::jlimit (1.0, (double) delayBufferLength - 2.0,
                                                baseDelaySamples + modulationSamples);
        const auto feedback = feedbackSmoother.getNextValue();
        const auto mix = mixSmoother.getNextValue();
        const auto outputGain = outputSmoother.getNextValue();

        for (int channel = 0; channel < juce::jmin (inputChannels, 2); ++channel)
        {
            auto* samples = buffer.getWritePointer (channel);
            const auto dry = samples[sample];
            sumSquares += (double) dry * (double) dry;
            peak = juce::jmax (peak, std::abs (dry));
            const auto sampleDifference = (double) dry - meterPreviousInput[(size_t) channel];
            differenceSquares += sampleDifference * sampleDifference;
            meterPreviousInput[(size_t) channel] = dry;

            double readPosition = (double) writePosition - delaySamples;
            while (readPosition < 0.0)
                readPosition += (double) delayBufferLength;
            const auto indexA = (int) readPosition;
            const auto indexB = (indexA + 1) % delayBufferLength;
            const auto fraction = readPosition - (double) indexA;
            const auto& channelDelay = delayBuffer[(size_t) channel];
            auto delayed = (float) ((1.0 - fraction) * channelDelay[(size_t) indexA]
                                    + fraction * channelDelay[(size_t) indexB]);

            // Delay-path high-pass, low-pass and tone shaping.
            const auto hpOut = hpPole * (hpPreviousOutput[(size_t) channel] + delayed
                                          - delayHpPreviousInput[(size_t) channel]);
            delayHpPreviousInput[(size_t) channel] = delayed;
            hpPreviousOutput[(size_t) channel] = hpOut;
            auto filtered = (float) (lpPreviousOutput[(size_t) channel]
                + lpAlpha * ((double) hpOut - lpPreviousOutput[(size_t) channel]));
            lpPreviousOutput[(size_t) channel] = filtered;

            const auto drive = 1.0f + analog * 4.0f;
            const auto analogWet = std::tanh (filtered * drive) / std::tanh (drive);
            filtered = juce::jmap (analog, filtered, analogWet);

            const auto feedbackInput = std::tanh (dry + filtered * feedback);
            delayBuffer[(size_t) channel][(size_t) writePosition] = feedbackInput;

            auto wet = filtered;
            for (int band = 0; band < 6; ++band)
                wet = eqFilters[(size_t) channel][(size_t) band].process (wet);

            samples[sample] = (dry * (1.0f - mix) + wet * mix) * outputGain;
        }

        writePosition = (writePosition + 1) % delayBufferLength;
        lfoPhase += juce::MathConstants<double>::twoPi * (double) modRate / currentSampleRate;
        if (lfoPhase >= juce::MathConstants<double>::twoPi)
            lfoPhase -= juce::MathConstants<double>::twoPi;
    }

    const auto rms = numSamples > 0 && inputChannels > 0
        ? (float) std::sqrt (sumSquares / (double) (numSamples * inputChannels)) : 0.0f;
    const auto sampleCount = (double) juce::jmax (1, numSamples * inputChannels);
    const auto differenceRms = std::sqrt (differenceSquares / sampleCount);
    // A level-normalised first-difference proxy is more stable than raw sample difference.
    // It is a coarse brightness indicator, not a substitute for a calibrated FFT spectrum.
    const auto brightness = rms > 1.0e-5f
        ? (float) juce::jlimit (0.0, 1.0, differenceRms / ((double) rms * 1.2)) : 0.5f;
    const auto crest = rms > 1.0e-5f ? peak / rms : 3.0f;
    measuredRms.store (0.85f * measuredRms.load() + 0.15f * rms);
    measuredBrightness.store (0.85f * measuredBrightness.load() + 0.15f * brightness);
    measuredCrestFactor.store (0.85f * measuredCrestFactor.load() + 0.15f * crest);
    measuredPeak.store (peak);
}

void SimkashVocalDelayAudioProcessor::analyzeAndSuggest (int contextPresetIndex)
{
    // Research-informed expert system. A genre preset supplies the genre/style hint;
    // input-level features adapt the wet-path brightness and modulation conservatively.
    // This is not represented as a trained neural network or automatic genre classifier.
    const auto safeIndex = juce::isPositiveAndBelow (contextPresetIndex, (int) simkash::ai::profiles.size())
        ? contextPresetIndex : 0;
    const auto& profile = simkash::ai::profiles[(size_t) safeIndex];
    const auto brightness = measuredBrightness.load();
    const auto crest = measuredCrestFactor.load();
    const auto inputPeak = measuredPeak.load();

    auto feedback = profile.feedback;
    auto mix = profile.mix;
    auto tone = profile.tone;
    auto highPass = profile.hp;
    auto lowPass = profile.lp;
    auto modulationDepth = profile.depth;
    auto analog = profile.analog;

    // Adapt only the delayed signal. Do not change the dry vocal level.
    if (brightness > 0.68f)
    {
        lowPass *= 0.88f;       // soften brighter/sibilant repeats
        tone -= 5.0f;
        highPass += 10.0f;
    }
    else if (brightness < 0.30f)
    {
        lowPass *= 1.12f;       // retain more upper detail for darker inputs
        tone += 4.0f;
    }

    if (crest > 5.0f)
    {
        feedback -= 3.0f;       // transient-heavy input: keep repeat buildup controlled
        modulationDepth *= 0.70f;
    }
    else if (crest < 2.2f)
    {
        modulationDepth *= 0.90f;
    }

    setParameterFromUi ("delayTime", (float) profile.divisionIndex);
    if (profile.divisionIndex == 14)
        setParameterFromUi ("freeMs", profile.freeMs);
    setParameterFromUi ("feedback", juce::jlimit (0.0f, 90.0f, feedback));
    setParameterFromUi ("delayMix", juce::jlimit (0.0f, 100.0f, mix));
    setParameterFromUi ("tone", juce::jlimit (0.0f, 100.0f, tone));
    setParameterFromUi ("hp", juce::jlimit (20.0f, 2000.0f, highPass));
    setParameterFromUi ("lp", juce::jlimit (1000.0f, 20000.0f, lowPass));
    setParameterFromUi ("modRate", profile.rate);
    setParameterFromUi ("modDepth", juce::jlimit (0.0f, 100.0f, modulationDepth));
    setParameterFromUi ("modMix", profile.modMix);
    setParameterFromUi ("analog", juce::jlimit (0.0f, 100.0f, analog));

    // Conservative output trim recommendation from observed input peak.
    // This is not a limiter and does not guarantee true-peak protection.
    const auto outputTrimDb = inputPeak > 0.95f ? -3.0f : (inputPeak > 0.75f ? -1.5f : 0.0f);
    setParameterFromUi ("output", outputTrimDb);

    // Shape the EQ on the wet/delay path only; leave the dry source unprocessed.
    for (int band = 0; band < 6; ++band)
    {
        const auto suffix = juce::String (band + 1);
        setParameterFromUi ("eqFreq" + suffix, simkash::ai::eqFrequencies[(size_t) band]);
        setParameterFromUi ("eqGain" + suffix, profile.eqGainDb[(size_t) band]);
        setParameterFromUi ("eqQ" + suffix, simkash::ai::eqQualities[(size_t) band]);
        setParameterFromUi ("eqType" + suffix, (float) simkash::ai::eqTypes[(size_t) band]);
    }
}

void SimkashVocalDelayAudioProcessor::applyFactoryPreset (int presetIndex)
{
    if (! juce::isPositiveAndBelow (presetIndex, (int) simkash::ai::profiles.size()))
        return;

    const auto& p = simkash::ai::profiles[(size_t) presetIndex];
    setParameterFromUi ("delayTime", (float) p.divisionIndex);
    if (p.divisionIndex == 14)
        setParameterFromUi ("freeMs", p.freeMs);
    setParameterFromUi ("feedback", p.feedback);
    setParameterFromUi ("delayMix", p.mix);
    setParameterFromUi ("tone", p.tone);
    setParameterFromUi ("hp", p.hp);
    setParameterFromUi ("lp", p.lp);
    setParameterFromUi ("modRate", p.rate);
    setParameterFromUi ("modDepth", p.depth);
    setParameterFromUi ("modMix", p.modMix);
    setParameterFromUi ("analog", p.analog);

    for (int band = 0; band < 6; ++band)
    {
        const auto suffix = juce::String (band + 1);
        setParameterFromUi ("eqFreq" + suffix, simkash::ai::eqFrequencies[(size_t) band]);
        setParameterFromUi ("eqGain" + suffix, p.eqGainDb[(size_t) band]);
        setParameterFromUi ("eqQ" + suffix, simkash::ai::eqQualities[(size_t) band]);
        setParameterFromUi ("eqType" + suffix, (float) simkash::ai::eqTypes[(size_t) band]);
    }
}

void SimkashVocalDelayAudioProcessor::savePresetToFile (const juce::File& file) const
{
    auto copy = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml (copy.createXml());
    if (xml != nullptr)
        file.replaceWithText (xml->toString());
}

bool SimkashVocalDelayAudioProcessor::loadPresetFromFile (const juce::File& file)
{
    if (! file.existsAsFile())
        return false;
    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr || ! xml->hasTagName (parameters.state.getType()))
        return false;
    parameters.replaceState (juce::ValueTree::fromXml (*xml));
    return true;
}

void SimkashVocalDelayAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    if (xml != nullptr)
        copyXmlToBinary (*xml, destData);
}

void SimkashVocalDelayAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (parameters.state.getType()))
        parameters.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SimkashVocalDelayAudioProcessor();
}
