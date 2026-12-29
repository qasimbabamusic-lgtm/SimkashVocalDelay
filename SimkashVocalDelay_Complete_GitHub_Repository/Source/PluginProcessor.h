#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <vector>

class SimkashVocalDelayAudioProcessor final : public juce::AudioProcessor
{
public:
    SimkashVocalDelayAudioProcessor();
    ~SimkashVocalDelayAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState parameters;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    double getEffectiveBpm() const noexcept { return effectiveBpm.load(); }
    void analyzeAndSuggest (int contextPresetIndex = -1);
    void applyFactoryPreset (int presetIndex);
    void savePresetToFile (const juce::File& file) const;
    bool loadPresetFromFile (const juce::File& file);

private:
    struct Biquad
    {
        double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
        double z1 = 0.0, z2 = 0.0;
        void setPeak (double sampleRate, double frequency, double q, double gainDb) noexcept;
        void setFilter (double sampleRate, double frequency, double q, double gainDb, int type) noexcept;
        float process (float input) noexcept;
        void reset() noexcept { z1 = z2 = 0.0; }
    };

    static float readParameter (const juce::AudioProcessorValueTreeState& state, const juce::String& id) noexcept;
    void setParameterFromUi (const juce::String& id, float value);
    double getDelayQuarterNotes (int divisionIndex) const noexcept;

    std::vector<std::vector<float>> delayBuffer;
    int writePosition = 0;
    int delayBufferLength = 0;
    double currentSampleRate = 44100.0;
    double lfoPhase = 0.0;
    std::array<std::array<Biquad, 6>, 2> eqFilters;
    std::array<double, 2> delayHpPreviousInput {}, hpPreviousOutput {}, lpPreviousOutput {};
    std::array<double, 2> meterPreviousInput {};

    std::atomic<double> effectiveBpm { 120.0 };
    std::atomic<float> measuredRms { 0.0f };
    std::atomic<float> measuredBrightness { 0.5f };
    std::atomic<float> measuredPeak { 0.0f };
    std::atomic<float> measuredCrestFactor { 3.0f };

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> mixSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> feedbackSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> outputSmoother;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SimkashVocalDelayAudioProcessor)
};
