#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <array>
#include <vector>

class SimkashLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    SimkashLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
};

class SimkashEQGraph final : public juce::Component
{
public:
    explicit SimkashEQGraph (juce::AudioProcessorValueTreeState& state);
    void setMultiBandView (bool enabled);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;

private:
    float frequencyToX (float frequency) const noexcept;
    float gainToY (float gainDb) const noexcept;
    float xToFrequency (float x) const noexcept;
    float yToGain (float y) const noexcept;
    void setParam (const juce::String& id, float value);

    juce::AudioProcessorValueTreeState& state;
    bool multiBandView = false;
    int selectedBand = -1;
};

class SimkashVocalDelayAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                                    private juce::Timer
{
public:
    explicit SimkashVocalDelayAudioProcessorEditor (SimkashVocalDelayAudioProcessor&);
    ~SimkashVocalDelayAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct KnobControl
    {
        juce::Slider slider;
        juce::Label caption;
        juce::Label value;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
        juce::String parameterId;
        juce::String suffix;
    };

    void addKnob (int index, const juce::String& parameterId, const juce::String& caption,
                  int centreX, int captionY, int knobY, int size, const juce::String& suffix);
    void configurePresetList();
    void presetChanged();
    void chooseSavePreset();
    void updateValueLabels();
    void timerCallback() override;
    void drawPanel (juce::Graphics&, juce::Rectangle<float>, float radius = 22.0f) const;

    SimkashVocalDelayAudioProcessor& processor;
    SimkashLookAndFeel lookAndFeel;
    std::array<KnobControl, 11> knobs;
    SimkashEQGraph eqGraph;

    juce::TextButton analyzeButton;
    juce::ComboBox presetBox;
    juce::TextButton saveButton;
    juce::TextButton favouriteButton;
    juce::TextButton multiBandButton;
    juce::Slider bpmSlider;
    juce::Label bpmReadout;
    juce::ToggleButton tempoMatchButton;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bpmAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> tempoAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> multiBandAttachment;
    std::vector<juce::File> savedPresetFiles;
    std::unique_ptr<juce::FileChooser> fileChooser;
    bool applyingPreset = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SimkashVocalDelayAudioProcessorEditor)
};
