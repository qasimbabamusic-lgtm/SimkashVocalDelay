#include "PluginEditor.h"

namespace
{
    const juce::Colour orange (0xffff7214);
    const juce::Colour orangeBright (0xffff9a25);
    const juce::Colour panelDark (0xff101012);
    const juce::Colour textWhite (0xfff2f2f2);

    juce::StringArray makePresetNames()
    {
        juce::StringArray names;
        const juce::StringArray categories {
            "STUDIO CLEAN", "RHYTHMIC DELAY", "VINTAGE / ANALOG", "STEREO / CREATIVE",
            "POP", "RAP", "HIP-HOP", "TRAP", "R&B", "DRILL", "DESI / PUNJABI"
        };
        const std::array<juce::StringArray, 11> groups {{
            { "Tight Vocal", "Soft Quarter", "Clean Slap", "Wide Vocal", "Short Echo" },
            { "Eighth Pulse", "Dotted Bounce", "Triplet Flow", "Sixteenth Rhythm", "Half-Time Echo" },
            { "Warm Tape", "Dark Tape", "BBD Character", "Dusty Cassette", "Saturated Echo" },
            { "Ping Pong", "Wide Offset", "Modulated Space", "Filter Sweep", "Vocal Throw" },
            { "Airy Pop", "Modern Pop", "Wide Hook", "Soft Pop Echo", "Pop Vocal Throw" },
            { "Tight Rap", "Rap Slap", "Adlib Throw", "Dark Verse", "Punchy Rap" },
            { "Golden Era", "Boom Bap Echo", "Dusty Vocal", "Classic Tape", "Wide Hip-Hop" },
            { "Triplet Bounce", "Trap Hook", "Fast Adlibs", "Dark Trap", "Stereo Trap" },
            { "Velvet Vocal", "Warm R&B", "Airy R&B", "Slow Jam", "Wide Harmony" },
            { "Cold Drill", "Drill Slap", "Dark Drill", "Drill Adlib", "Stereo Drill" },
            { "Desi Pop", "Punjabi Hook", "Folk Vocal", "Melodic Rap", "Punjabi Throw" }
        }};
        for (int group = 0; group < categories.size(); ++group)
        {
            names.add ("-- " + categories[group] + " --");
            for (const auto& name : groups[(size_t) group])
                names.add (name);
        }
        return names;
    }

    float getValue (const juce::AudioProcessorValueTreeState& state, const juce::String& id)
    {
        if (const auto* value = state.getRawParameterValue (id))
            return value->load();
        return 0.0f;
    }
}

SimkashLookAndFeel::SimkashLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, textWhite);
    setColour (juce::ComboBox::textColourId, textWhite);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff171719));
    setColour (juce::PopupMenu::textColourId, textWhite);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, orange.withAlpha (0.35f));
    setColour (juce::PopupMenu::highlightedTextColourId, textWhite);
}

void SimkashLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float startAngle, float endAngle,
                                           juce::Slider&)
{
    const auto diameter = (float) juce::jmin (width, height) * 0.78f;
    const auto centreX = (float) x + (float) width * 0.5f;
    const auto centreY = (float) y + (float) height * 0.48f;
    const auto radius = diameter * 0.5f;
    const auto angle = startAngle + sliderPos * (endAngle - startAngle);

    juce::Path arc;
    arc.addCentredArc (centreX, centreY, radius + 8.0f, radius + 8.0f, 0.0f,
                       startAngle, endAngle, true);
    g.setColour (juce::Colour (0xff40200d));
    g.strokePath (arc, juce::PathStrokeType (8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path active;
    active.addCentredArc (centreX, centreY, radius + 8.0f, radius + 8.0f, 0.0f,
                          startAngle, angle, true);
    g.setColour (orange);
    g.strokePath (active, juce::PathStrokeType (8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Rectangle<float> body (centreX - radius + 3.0f, centreY - radius + 3.0f,
                                 diameter - 6.0f, diameter - 6.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff55565a), body.getX(), body.getY(),
                                             juce::Colour (0xff151619), body.getRight(), body.getBottom(), false));
    g.fillEllipse (body);
    g.setColour (juce::Colour (0xff080809));
    g.drawEllipse (body, 2.0f);

    juce::Path pointer;
    const auto pointerLength = radius * 0.69f;
    pointer.startNewSubPath (centreX, centreY);
    pointer.lineTo (centreX + std::sin (angle) * pointerLength,
                    centreY - std::cos (angle) * pointerLength);
    g.setColour (juce::Colour (0xfff4f4f4));
    g.strokePath (pointer, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void SimkashLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                                       int, int, int, int, juce::ComboBox& box)
{
    auto bounds = juce::Rectangle<float> (0.5f, 0.5f, (float) width - 1.0f, (float) height - 1.0f);
    g.setColour (isButtonDown ? juce::Colour (0xff292016) : juce::Colour (0xff08090a));
    g.fillRoundedRectangle (bounds, 12.0f);
    g.setColour (orange.withAlpha (0.75f));
    g.drawRoundedRectangle (bounds, 12.0f, 1.4f);
    juce::Path arrow;
    const auto cx = (float) width - 23.0f;
    const auto cy = (float) height * 0.5f;
    arrow.startNewSubPath (cx - 6.0f, cy - 3.0f);
    arrow.lineTo (cx, cy + 3.0f);
    arrow.lineTo (cx + 6.0f, cy - 3.0f);
    g.setColour (textWhite);
    g.strokePath (arrow, juce::PathStrokeType (2.0f));
    juce::ignoreUnused (box);
}

void SimkashLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                              const juce::Colour&, bool highlighted, bool down)
{
    auto bounds = button.getLocalBounds().toFloat().reduced (0.7f);
    const auto fill = down ? juce::Colour (0xff4a210a) : (highlighted ? juce::Colour (0xff2a170c) : juce::Colour (0xff0b0c0e));
    g.setColour (fill);
    g.fillRoundedRectangle (bounds, 11.0f);
    g.setColour (button.getToggleState() ? orangeBright : orange.withAlpha (0.8f));
    g.drawRoundedRectangle (bounds, 11.0f, 1.5f);
}

SimkashEQGraph::SimkashEQGraph (juce::AudioProcessorValueTreeState& s) : state (s) {}

void SimkashEQGraph::setMultiBandView (bool enabled)
{
    multiBandView = enabled;
    repaint();
}

float SimkashEQGraph::frequencyToX (float frequency) const noexcept
{
    const auto bounds = getLocalBounds().toFloat().reduced (2.0f, 0.0f);
    const auto norm = std::log (juce::jlimit (20.0f, 20000.0f, frequency) / 20.0f) / std::log (1000.0f);
    return bounds.getX() + norm * bounds.getWidth();
}

float SimkashEQGraph::gainToY (float gainDb) const noexcept
{
    const auto bounds = getLocalBounds().toFloat().reduced (0.0f, 5.0f);
    return bounds.getCentreY() - (gainDb / 14.0f) * bounds.getHeight() * 0.5f;
}

float SimkashEQGraph::xToFrequency (float x) const noexcept
{
    const auto bounds = getLocalBounds().toFloat().reduced (2.0f, 0.0f);
    const auto n = juce::jlimit (0.0f, 1.0f, (x - bounds.getX()) / bounds.getWidth());
    return 20.0f * std::pow (1000.0f, n);
}

float SimkashEQGraph::yToGain (float y) const noexcept
{
    const auto bounds = getLocalBounds().toFloat().reduced (0.0f, 5.0f);
    return juce::jlimit (-12.0f, 12.0f, (bounds.getCentreY() - y) / (bounds.getHeight() * 0.5f) * 14.0f);
}

void SimkashEQGraph::setParam (const juce::String& id, float value)
{
    if (auto* parameter = state.getParameter (id))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}

void SimkashEQGraph::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff08090a));
    g.fillRoundedRectangle (bounds, 8.0f);

    const auto left = bounds.getX() + 1.0f;
    const auto right = bounds.getRight() - 1.0f;
    const auto top = bounds.getY() + 2.0f;
    const auto bottom = bounds.getBottom() - 2.0f;

    for (int i = 0; i <= 6; ++i)
    {
        const auto y = juce::jmap ((float) i, 0.0f, 6.0f, top, bottom);
        g.setColour (juce::Colour (0xff353638));
        g.drawHorizontalLine ((int) y, left, right);
    }
    for (int i = 0; i <= 12; ++i)
    {
        const auto x = juce::jmap ((float) i, 0.0f, 12.0f, left, right);
        g.setColour (juce::Colour (0xff292a2c));
        g.drawVerticalLine ((int) x, top, bottom);
    }

    const std::array<float, 6> bandFreqs {
        getValue (state, "eqFreq1"), getValue (state, "eqFreq2"), getValue (state, "eqFreq3"),
        getValue (state, "eqFreq4"), getValue (state, "eqFreq5"), getValue (state, "eqFreq6")
    };
    const std::array<float, 6> bandGains {
        getValue (state, "eqGain1"), getValue (state, "eqGain2"), getValue (state, "eqGain3"),
        getValue (state, "eqGain4"), getValue (state, "eqGain5"), getValue (state, "eqGain6")
    };
    const std::array<float, 6> bandQs {
        getValue (state, "eqQ1"), getValue (state, "eqQ2"), getValue (state, "eqQ3"),
        getValue (state, "eqQ4"), getValue (state, "eqQ5"), getValue (state, "eqQ6")
    };

    if (multiBandView)
    {
        for (int band = 0; band < 6; ++band)
        {
            const auto x = frequencyToX (bandFreqs[(size_t) band]);
            const auto width = juce::jlimit (20.0f, 120.0f, 55.0f / bandQs[(size_t) band]);
            g.setColour (orange.withAlpha (0.055f));
            g.fillRoundedRectangle (x - width * 0.5f, top + 2.0f, width, bottom - top - 4.0f, 5.0f);
        }
    }

    juce::Path response;
    for (int point = 0; point <= 240; ++point)
    {
        const auto x = juce::jmap ((float) point, 0.0f, 240.0f, left, right);
        const auto frequency = xToFrequency (x);
        float totalGain = 0.0f;
        for (int band = 0; band < 6; ++band)
        {
            const auto octaves = std::log2 (frequency / bandFreqs[(size_t) band]);
            const auto width = 0.72f / juce::jmax (0.15f, bandQs[(size_t) band]);
            totalGain += bandGains[(size_t) band] * std::exp (-0.5f * (octaves / width) * (octaves / width));
        }
        const auto y = gainToY (juce::jlimit (-12.0f, 12.0f, totalGain));
        if (point == 0) response.startNewSubPath (x, y); else response.lineTo (x, y);
    }
    g.setColour (orange.withAlpha (0.18f));
    g.strokePath (response, juce::PathStrokeType (8.0f, juce::PathStrokeType::curved));
    g.setColour (orangeBright);
    g.strokePath (response, juce::PathStrokeType (3.6f, juce::PathStrokeType::curved));

    for (int band = 0; band < 6; ++band)
    {
        const auto x = frequencyToX (bandFreqs[(size_t) band]);
        const auto y = gainToY (bandGains[(size_t) band]);
        g.setColour (juce::Colour (0xff702b08));
        g.fillEllipse (x - 18.0f, y - 18.0f, 36.0f, 36.0f);
        g.setColour (orange);
        g.fillEllipse (x - 15.0f, y - 15.0f, 30.0f, 30.0f);
        g.setColour (juce::Colours::white);
        g.setFont (juce::Font (17.0f, juce::Font::bold));
        g.drawFittedText (juce::String (band + 1), (int) x - 12, (int) y - 12, 24, 24,
                          juce::Justification::centred, 1);
    }
}

void SimkashEQGraph::mouseDown (const juce::MouseEvent& event)
{
    const std::array<float, 6> freqs {
        getValue (state, "eqFreq1"), getValue (state, "eqFreq2"), getValue (state, "eqFreq3"),
        getValue (state, "eqFreq4"), getValue (state, "eqFreq5"), getValue (state, "eqFreq6")
    };
    float bestDistance = 30.0f;
    selectedBand = -1;
    for (int band = 0; band < 6; ++band)
    {
        const auto dx = frequencyToX (freqs[(size_t) band]) - (float) event.x;
        const auto dy = gainToY (getValue (state, "eqGain" + juce::String (band + 1))) - (float) event.y;
        const auto distance = std::sqrt (dx * dx + dy * dy);
        if (distance < bestDistance)
        {
            bestDistance = distance;
            selectedBand = band;
        }
    }
    if (selectedBand >= 0 && event.mods.isRightButtonDown())
    {
        juce::PopupMenu menu;
        menu.addItem (1, "Bell");
        menu.addItem (2, "Low Shelf");
        menu.addItem (3, "High Shelf");
        menu.addItem (4, "Notch");
        menu.addItem (5, "High Pass");
        menu.addItem (6, "Low Pass");
        const auto suffix = juce::String (selectedBand + 1);
        menu.showMenuAsync (juce::PopupMenu::Options(), [this, suffix] (int result)
        {
            if (result > 0)
                setParam ("eqType" + suffix, (float) (result - 1));
            repaint();
        });
        return;
    }
    if (selectedBand >= 0)
        mouseDrag (event);
}

void SimkashEQGraph::mouseDrag (const juce::MouseEvent& event)
{
    if (selectedBand < 0)
        return;
    const auto suffix = juce::String (selectedBand + 1);
    setParam ("eqFreq" + suffix, xToFrequency ((float) event.x));
    setParam ("eqGain" + suffix, yToGain ((float) event.y));
    repaint();
}

SimkashVocalDelayAudioProcessorEditor::SimkashVocalDelayAudioProcessorEditor (SimkashVocalDelayAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p), eqGraph (p.parameters)
{
    setLookAndFeel (&lookAndFeel);
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio (1672.0 / 941.0);
    setResizeLimits (1100, 620, 2200, 1238);
    setSize (1672, 941);

    addKnob (0, "delayTime", "Time", 128, 333, 363, 114, "");
    addKnob (1, "feedback", "Feedback", 314, 333, 363, 114, "%");
    addKnob (2, "delayMix", "Mix", 500, 333, 363, 114, "%");
    addKnob (3, "tone", "Tone", 725, 333, 363, 114, "%");
    addKnob (4, "hp", "HP", 891, 333, 363, 114, " Hz");
    addKnob (5, "lp", "LP", 1057, 333, 363, 114, " Hz");
    addKnob (6, "modRate", "Rate", 1263, 340, 370, 108, " Hz");
    addKnob (7, "modDepth", "Depth", 1405, 340, 370, 108, "%");
    addKnob (8, "modMix", "Mix", 1547, 340, 370, 108, "%");
    addKnob (9, "analog", "Analog", 1523, 570, 610, 100, "%");
    addKnob (10, "output", "Output", 1523, 754, 790, 100, " dB");

    analyzeButton.setButtonText ("AI ANALYZER\nAnalyze incoming audio");
    analyzeButton.setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    analyzeButton.setColour (juce::TextButton::textColourOffId, textWhite);
    analyzeButton.onClick = [this]
    {
        const auto selectedPresetId = presetBox.getSelectedId();
        const auto contextPresetIndex = (selectedPresetId >= 100 && selectedPresetId < 155)
            ? selectedPresetId - 100 : -1;
        processor.analyzeAndSuggest (contextPresetIndex);
        analyzeButton.setButtonText ("AI ANALYZER\nDraft settings applied");
        juce::Timer::callAfterDelay (1800, [safe = juce::Component::SafePointer<juce::TextButton> (&analyzeButton)]
        {
            if (safe != nullptr)
                safe->setButtonText ("AI ANALYZER\nAnalyze incoming audio");
        });
        updateValueLabels();
    };
    addAndMakeVisible (analyzeButton);

    configurePresetList();
    presetBox.setTextWhenNothingSelected ("Default Preset");
    presetBox.onChange = [this] { presetChanged(); };
    addAndMakeVisible (presetBox);

    saveButton.setButtonText ("▣");
    saveButton.setTooltip ("Save current settings as a user preset");
    saveButton.onClick = [this] { chooseSavePreset(); };
    addAndMakeVisible (saveButton);

    favouriteButton.setButtonText ("☆");
    favouriteButton.setTooltip ("Mark selected preset as favourite (session only in this build)");
    favouriteButton.setClickingTogglesState (true);
    favouriteButton.onClick = [this]
    {
        favouriteButton.setButtonText (favouriteButton.getToggleState() ? "★" : "☆");
    };
    addAndMakeVisible (favouriteButton);

    bpmSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    bpmSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    bpmSlider.setRange (40.0, 240.0, 0.1);
    bpmSlider.setColour (juce::Slider::trackColourId, orange);
    bpmSlider.setColour (juce::Slider::thumbColourId, orangeBright);
    bpmAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.parameters, "manualBpm", bpmSlider);
    addAndMakeVisible (bpmSlider);

    bpmReadout.setJustificationType (juce::Justification::centred);
    bpmReadout.setColour (juce::Label::textColourId, textWhite);
    bpmReadout.setFont (juce::Font (21.0f, juce::Font::bold));
    addAndMakeVisible (bpmReadout);

    tempoMatchButton.setButtonText ("Tempo Match");
    tempoMatchButton.setColour (juce::ToggleButton::textColourId, textWhite);
    tempoAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.parameters, "tempoMatch", tempoMatchButton);
    addAndMakeVisible (tempoMatchButton);

    multiBandButton.setButtonText ("▥  Multi Band");
    multiBandButton.setClickingTogglesState (true);
    multiBandButton.onClick = [this] { eqGraph.setMultiBandView (multiBandButton.getToggleState()); };
    multiBandAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.parameters, "multiBandView", multiBandButton);
    addAndMakeVisible (multiBandButton);
    addAndMakeVisible (eqGraph);

    startTimerHz (10);
    updateValueLabels();
}

SimkashVocalDelayAudioProcessorEditor::~SimkashVocalDelayAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void SimkashVocalDelayAudioProcessorEditor::addKnob (int index, const juce::String& parameterId,
                                                      const juce::String& caption, int centreX,
                                                      int captionY, int knobY, int size,
                                                      const juce::String& suffix)
{
    auto& knob = knobs[(size_t) index];
    knob.parameterId = parameterId;
    knob.suffix = suffix;
    knob.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    knob.slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    knob.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                     juce::MathConstants<float>::pi * 2.75f, true);
    knob.slider.setLookAndFeel (&lookAndFeel);
    knob.caption.setText (caption, juce::dontSendNotification);
    knob.caption.setJustificationType (juce::Justification::centred);
    knob.caption.setColour (juce::Label::textColourId, textWhite);
    knob.caption.setFont (juce::Font (23.0f, juce::Font::bold));
    knob.value.setJustificationType (juce::Justification::centred);
    knob.value.setColour (juce::Label::textColourId, textWhite);
    knob.value.setFont (juce::Font (22.0f, juce::Font::bold));

    if (parameterId == "delayTime")
        knob.slider.setRange (0.0, 14.0, 1.0);
    else if (parameterId == "hp" || parameterId == "lp")
        knob.slider.setSkewFactorFromMidPoint (parameterId == "hp" ? 180.0 : 6500.0);

    knob.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.parameters, parameterId, knob.slider);
    addAndMakeVisible (knob.caption);
    addAndMakeVisible (knob.slider);
    addAndMakeVisible (knob.value);
    juce::ignoreUnused (centreX, captionY, knobY, size);
}

void SimkashVocalDelayAudioProcessorEditor::configurePresetList()
{
    const auto categoryNames = juce::StringArray {
        "STUDIO CLEAN", "RHYTHMIC DELAY", "VINTAGE / ANALOG", "STEREO / CREATIVE",
        "POP", "RAP", "HIP-HOP", "TRAP", "R&B", "DRILL", "DESI / PUNJABI"
    };
    const auto groups = makePresetNames();
    presetBox.addItem ("Default Preset", 1);
    int itemId = 100;
    int cursor = 0;
    for (int group = 0; group < categoryNames.size(); ++group)
    {
        presetBox.addSectionHeading (categoryNames[group]);
        for (int slot = 0; slot < 5; ++slot)
        {
            ++cursor;
            presetBox.addItem (groups[cursor], itemId++);
        }
    }

    const auto presetFolder = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("Qasim Baba Music").getChildFile ("Simkash").getChildFile ("Presets");
    presetFolder.createDirectory();
    presetBox.addSectionHeading ("MY PRESETS");
    const auto presetFiles = presetFolder.findChildFiles (juce::File::findFiles, false, "*.skpreset");
    for (const auto& file : presetFiles)
    {
        savedPresetFiles.push_back (file);
        presetBox.addItem (file.getFileNameWithoutExtension(), 1000 + (int) savedPresetFiles.size() - 1);
    }
    presetBox.setSelectedId (1, juce::dontSendNotification);
}

void SimkashVocalDelayAudioProcessorEditor::presetChanged()
{
    if (applyingPreset)
        return;
    const auto id = presetBox.getSelectedId();
    if (id >= 100 && id < 155)
    {
        processor.applyFactoryPreset (id - 100);
        updateValueLabels();
    }
    else if (id >= 1000)
    {
        const auto index = id - 1000;
        if (juce::isPositiveAndBelow (index, (int) savedPresetFiles.size()))
            processor.loadPresetFromFile (savedPresetFiles[(size_t) index]);
        updateValueLabels();
    }
}

void SimkashVocalDelayAudioProcessorEditor::chooseSavePreset()
{
    const auto presetFolder = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("Qasim Baba Music").getChildFile ("Simkash").getChildFile ("Presets");
    presetFolder.createDirectory();
    fileChooser = std::make_unique<juce::FileChooser> (
        "Save Simkash preset", presetFolder.getChildFile ("My Vocal Preset.skpreset"), "*.skpreset");
    fileChooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
        [safe = juce::Component::SafePointer<SimkashVocalDelayAudioProcessorEditor> (this)] (const juce::FileChooser& chooser)
        {
            if (safe == nullptr)
                return;
            auto file = chooser.getResult();
            if (file == juce::File {})
                return;
            file = file.withFileExtension ("skpreset");
            safe->processor.savePresetToFile (file);
            if (std::find (safe->savedPresetFiles.begin(), safe->savedPresetFiles.end(), file) == safe->savedPresetFiles.end())
            {
                safe->savedPresetFiles.push_back (file);
                safe->presetBox.addItem (file.getFileNameWithoutExtension(), 999 + (int) safe->savedPresetFiles.size());
            }
        });
}

void SimkashVocalDelayAudioProcessorEditor::updateValueLabels()
{
    const juce::StringArray divisions { "1/1", "1/2", "1/2D", "1/2T", "1/4", "1/4D", "1/4T",
        "1/8", "1/8D", "1/8T", "1/16", "1/16D", "1/16T", "1/32", "Free" };

    for (auto& knob : knobs)
    {
        const auto value = knob.slider.getValue();
        juce::String text;
        if (knob.parameterId == "delayTime")
            text = divisions[juce::jlimit (0, divisions.size() - 1, (int) std::round (value))];
        else if (knob.parameterId == "hp" || knob.parameterId == "lp")
            text = juce::String (value, value >= 1000.0 ? 1 : 0) + knob.suffix;
        else if (knob.parameterId == "modRate")
            text = juce::String (value, 2) + knob.suffix;
        else if (knob.parameterId == "output")
            text = juce::String (value, 1) + knob.suffix;
        else
            text = juce::String (value, 0) + knob.suffix;
        knob.value.setText (text, juce::dontSendNotification);
    }

    const auto matched = getValue (processor.parameters, "tempoMatch") >= 0.5f;
    const auto bpm = matched ? processor.getEffectiveBpm() : getValue (processor.parameters, "manualBpm");
    bpmReadout.setText (juce::String (bpm, 2) + " BPM", juce::dontSendNotification);
}

void SimkashVocalDelayAudioProcessorEditor::timerCallback()
{
    updateValueLabels();
}

void SimkashVocalDelayAudioProcessorEditor::drawPanel (juce::Graphics& g, juce::Rectangle<float> bounds, float radius) const
{
    g.setColour (juce::Colour (0xff050506).withAlpha (0.82f));
    g.fillRoundedRectangle (bounds.translated (0.0f, 3.0f), radius);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1a1a1c), bounds.getX(), bounds.getY(),
                                             panelDark, bounds.getRight(), bounds.getBottom(), false));
    g.fillRoundedRectangle (bounds, radius);
    g.setColour (orange.withAlpha (0.88f));
    g.drawRoundedRectangle (bounds, radius, 1.6f);
}

void SimkashVocalDelayAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto sx = (float) getWidth() / 1672.0f;
    const auto sy = (float) getHeight() / 941.0f;
    g.addTransform (juce::AffineTransform::scale (sx, sy));
    g.fillAll (juce::Colour (0xff050506));

    // Header rails and brand zone follow the uploaded 1672 x 941 reference canvas.
    juce::Path upperRail;
    upperRail.startNewSubPath (0.0f, 91.0f);
    upperRail.lineTo (510.0f, 91.0f);
    upperRail.lineTo (540.0f, 104.0f);
    upperRail.lineTo (1126.0f, 104.0f);
    upperRail.lineTo (1160.0f, 91.0f);
    upperRail.lineTo (1672.0f, 91.0f);
    g.setColour (orange.withAlpha (0.85f));
    g.strokePath (upperRail, juce::PathStrokeType (3.0f));

    g.setColour (juce::Colour (0xff151517));
    g.fillRoundedRectangle (juce::Rectangle<float> (22, 8, 422, 80), 28.0f);
    g.setColour (orange.withAlpha (0.7f));
    g.drawRoundedRectangle (juce::Rectangle<float> (22, 8, 422, 80), 28.0f, 1.5f);
    g.setColour (textWhite);
    g.setFont (juce::Font (21.0f));
    g.drawText ("Powered by", 96, 18, 250, 27, juce::Justification::left);
    g.setColour (orangeBright);
    g.setFont (juce::Font (25.0f, juce::Font::bold));
    g.drawText ("Qasim Baba Music", 96, 45, 300, 31, juce::Justification::left);

    g.setColour (orange);
    g.setFont (juce::Font (72.0f, juce::Font::bold | juce::Font::italic));
    g.drawFittedText ("Simkash", 585, -1, 500, 88, juce::Justification::centred, 1);
    g.setColour (textWhite);
    g.setFont (juce::Font (26.0f, juce::Font::bold));
    g.drawFittedText ("V O C A L   D E L A Y", 620, 88, 430, 30, juce::Justification::centred, 1);

    g.setColour (textWhite);
    g.setFont (juce::Font (22.0f, juce::Font::bold));
    g.drawText ("v2.0", 1326, 30, 80, 37, juce::Justification::centred);
    g.setColour (orange);
    g.fillEllipse (1400, 41, 20, 20);
    g.setColour (juce::Colour (0xff09090a));
    g.fillEllipse (1406, 47, 8, 8);
    g.setColour (orange);
    g.drawLine (1448.0f, 27.0f, 1448.0f, 76.0f, 2.0f);
    g.setColour (textWhite);
    g.setFont (juce::Font (39.0f));
    g.drawText (juce::String::fromUTF8 ("⚙"), 1474, 25, 52, 49, juce::Justification::centred);
    g.drawText (juce::String::fromUTF8 ("ⓘ"), 1547, 25, 52, 49, juce::Justification::centred);

    // Main reference panels.
    drawPanel (g, { 18, 121, 1284, 134 }, 21.0f);
    drawPanel (g, { 1316, 120, 314, 136 }, 22.0f);
    drawPanel (g, { 18, 273, 1140, 257 }, 24.0f);
    drawPanel (g, { 1178, 273, 452, 257 }, 24.0f);
    drawPanel (g, { 18, 548, 1366, 331 }, 24.0f);
    drawPanel (g, { 1404, 548, 226, 189 }, 23.0f);
    drawPanel (g, { 1404, 753, 226, 151 }, 23.0f);

    // Analyzer icon tile and animated-looking spectrum bars (visual meter only).
    g.setColour (orange.withAlpha (0.16f));
    g.fillRoundedRectangle (35, 137, 90, 91, 18.0f);
    g.setColour (orange);
    g.drawRoundedRectangle (35, 137, 90, 91, 18.0f, 3.0f);
    const std::array<int, 25> bars { 11, 18, 34, 48, 61, 75, 54, 42, 69, 82, 64, 38, 28, 55, 80, 72, 51, 34, 60, 88, 67, 46, 30, 53, 72 };
    for (int i = 0; i < (int) bars.size(); ++i)
    {
        const auto x = 365.0f + (float) i * 17.0f;
        const auto h = (float) bars[(size_t) i];
        g.setColour (orange.withAlpha (0.8f));
        g.fillRoundedRectangle (x, 238.0f - h, 10.0f, h, 2.0f);
    }
    g.setColour (orange);
    g.fillEllipse (329, 155, 22, 22);
    g.setColour (juce::Colour (0xff070708));
    g.fillEllipse (335, 161, 10, 10);
    g.setColour (orange.withAlpha (0.9f));
    g.drawLine (840.0f, 140.0f, 840.0f, 240.0f, 2.0f);

    // Section headers / small labels.
    g.setColour (orange);
    g.fillRoundedRectangle (18, 274, 230, 52, 18.0f);
    g.setColour (juce::Colour (0xff111113));
    g.fillRect (108, 274, 140, 52);
    g.setColour (textWhite);
    g.setFont (juce::Font (28.0f, juce::Font::bold));
    g.drawText ("Delay", 136, 283, 120, 40, juce::Justification::left);
    g.setColour (orange);
    g.fillRoundedRectangle (1178, 274, 260, 52, 18.0f);
    g.setColour (juce::Colour (0xff111113));
    g.fillRect (1273, 274, 165, 52);
    g.setColour (textWhite);
    g.drawText ("Modulation", 1285, 283, 200, 40, juce::Justification::left);

    g.setColour (orange);
    g.fillRoundedRectangle (18, 549, 298, 54, 17.0f);
    g.setColour (juce::Colour (0xff111113));
    g.fillRect (113, 549, 203, 54);
    g.setColour (textWhite);
    g.drawText ("6-Band EQ", 138, 560, 180, 36, juce::Justification::left);

    // EQ scale labels.
    g.setFont (juce::Font (18.0f));
    g.setColour (textWhite);
    const std::array<juce::String, 5> dbLabels { "12 dB", "6 dB", "0 dB", "-6 dB", "-12 dB" };
    for (int i = 0; i < 5; ++i)
        g.drawText (dbLabels[(size_t) i], 30, 631 + i * 48, 68, 26, juce::Justification::centredLeft);
    const std::array<juce::String, 10> hzLabels { "20", "50", "100", "200", "500", "1k", "2k", "5k", "10k", "20k" };
    const std::array<int, 10> hzX { 110, 242, 362, 490, 625, 765, 890, 1035, 1173, 1304 };
    for (int i = 0; i < 10; ++i)
        g.drawText (hzLabels[i], hzX[(size_t) i] - 22, 836, 48, 25, juce::Justification::centred);

    // Right column icons / labels.
    g.setColour (orange);
    g.setFont (juce::Font (42.0f, juce::Font::bold));
    g.drawText (juce::String::fromUTF8 ("♬"), 1338, 126, 48, 48, juce::Justification::centred);
    g.setColour (textWhite);
    g.setFont (juce::Font (25.0f, juce::Font::bold));
    g.drawText ("TEMPO", 1398, 128, 150, 34, juce::Justification::left);
    g.setColour (orange);
    g.setFont (juce::Font (39.0f));
    g.drawText (juce::String::fromUTF8 ("⟳"), 1335, 201, 53, 43, juce::Justification::centred);

    g.setColour (orange);
    g.setFont (juce::Font (54.0f));
    g.drawText (juce::String::fromUTF8 ("♜"), 1424, 556, 54, 65, juce::Justification::centred);

    // Thin orange lower trim, matching the reference's illuminated edge.
    juce::Path lowerGlow;
    lowerGlow.startNewSubPath (20.0f, 881.0f);
    lowerGlow.lineTo (1400.0f, 881.0f);
    lowerGlow.lineTo (1430.0f, 902.0f);
    lowerGlow.lineTo (1647.0f, 902.0f);
    g.setColour (orange.withAlpha (0.8f));
    g.strokePath (lowerGlow, juce::PathStrokeType (3.0f));
}

void SimkashVocalDelayAudioProcessorEditor::resized()
{
    const auto sx = (float) getWidth() / 1672.0f;
    const auto sy = (float) getHeight() / 941.0f;
    const auto place = [sx, sy] (juce::Component& component, float x, float y, float w, float h)
    {
        component.setBounds (juce::roundToInt (x * sx), juce::roundToInt (y * sy),
                             juce::roundToInt (w * sx), juce::roundToInt (h * sy));
    };

    struct Position { float cx, captionY, knobY; int size; };
    const std::array<Position, 11> positions {{
        { 128, 333, 363, 114 }, { 314, 333, 363, 114 }, { 500, 333, 363, 114 },
        { 725, 333, 363, 114 }, { 891, 333, 363, 114 }, { 1057, 333, 363, 114 },
        { 1263, 340, 370, 108 }, { 1405, 340, 370, 108 }, { 1547, 340, 370, 108 },
        { 1523, 570, 610, 100 }, { 1523, 754, 790, 100 }
    }};
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const auto& p = positions[i];
        auto& knob = knobs[i];
        place (knob.caption, p.cx - 75.0f, p.captionY, 150.0f, 29.0f);
        place (knob.slider, p.cx - p.size * 0.5f, p.knobY, (float) p.size, (float) p.size);
        place (knob.value, p.cx - 60.0f, p.knobY + p.size - 2.0f, 120.0f, 34.0f);
    }

    place (analyzeButton, 150, 148, 245, 74);
    place (presetBox, 880, 176, 254, 46);
    place (saveButton, 1151, 174, 55, 55);
    place (favouriteButton, 1222, 174, 55, 55);
    place (bpmReadout, 1385, 160, 212, 44);
    place (bpmSlider, 1385, 193, 212, 10);
    place (tempoMatchButton, 1397, 211, 205, 36);
    place (multiBandButton, 1096, 558, 262, 48);
    place (eqGraph, 110, 614, 1255, 210);
}
