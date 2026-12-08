#include "PluginProcessor.h"
#include "PluginEditor.h"
// Layout budget - VERIFY ARITHMETICALLY before every build (FM Synth
// lesson: a knob row once overflowed the window by ~140 px).
// Window 680x516, padding 16 -> inner 648 wide, y 16..500 (484 high):
//  title 30 + gap6 + selector 28 + gap8 = 72          (y 16..88)
//  combo row (Machine / Tape dropdowns) 28 + gap6 = 34    (..122)
//  Speed row 30 + gap4 = 34                               (..156)
//  Cal row 30 + gap6 = 36                                 (..192)
//  meter block: bar row 20 + gap2 + hint 14 + gap6 = 42   (..234)
//  knob row A (Drive/Bias/Wow-Flutter/Noise) 130 + gap6
//    = 136                                                (..370)
//  knob row B (Mix/Output) 130                            (..500)
//  total used height = 484 <= 484 (exact); the version label sits
//  in the bottom-right corner strip of the padding (y 501..514).
//  Selector row: Preset label 56+6 + combo 200 = 262 from the
//  left; from the right ON toggle 76 + gap8 + A26+4+copy28+4+B26
//  = 172; 262 + 172 = 434 <= 648 (middle stays empty).
//  Combo row: Machine label 64 + combo 250 + gap12 + Tape label 46
//  + combo 250 = 622 <= 648.
//  Segmented rows (Speed / Cal): row label 70
//  + 3 buttons x 186 + 2 gaps x 6 = 640 <= 648 (8 px spare).
//  Meter row: label 90 + meter 558 = 648 exactly.
//  Knob row A: 4 knobs x 162 (648/4).
//  Knob row B: Mix / Output in the first two of the same 4 columns
//  (162 each) so every knob is the same size; right half empty.
ReviTapeLiteAudioProcessorEditor::ReviTapeLiteAudioProcessorEditor (ReviTapeLiteAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    auto& apvts = audioProcessor.getValueTreeState();
    // Factory preset names come from the preset parameter itself, so
    // the menu can never drift from the processor's list.
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (ReviTapeLiteAudioProcessor::presetParameterID)))
        factoryPresetNames = choice->choices;
    titleLabel.setText (JucePlugin_Name, juce::dontSendNotification);
    titleLabel.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    titleLabel.setColour (juce::Label::textColourId, juce::Colours::whitesmoke);
    titleLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (titleLabel);
    presetLabel.setText ("Preset", juce::dontSendNotification);
    presetLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    presetLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (presetLabel);
    addAndMakeVisible (presetBox);
    rebuildPresetMenu();
    presetBox.onChange = [this] { handlePresetSelection(); };
    for (auto* b : { &abButtonA, &abButtonB })
    {
        b->setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3a3a40));
        b->setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff4da3ff));
        b->setColour (juce::TextButton::textColourOffId, juce::Colours::lightgrey);
        b->setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        addAndMakeVisible (*b);
    }
    abButtonA.onClick = [this] { audioProcessor.setActiveABSlot (0); updateABButtons(); };
    abButtonB.onClick = [this] { audioProcessor.setActiveABSlot (1); updateABButtons(); };
    // ">" ASCII at 28 px wide - do NOT change back to U+2192: it
    // rendered as "..." in Studio One (ReviComp 2A bug, fixed v1.0.1).
    abCopyButton.setButtonText (">");
    abCopyButton.setTitle ("Copy A to B"); abCopyButton.setTooltip ("Copy A to B");
    abCopyButton.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3a3a40));
    abCopyButton.setColour (juce::TextButton::textColourOffId, juce::Colours::lightgrey);
    abCopyButton.onClick = [this] { audioProcessor.copyABSlotAToB(); updateABButtons(); };
    addAndMakeVisible (abCopyButton);
    updateABButtons();
    powerToggle.setColour (juce::ToggleButton::textColourId, juce::Colours::whitesmoke);
    powerToggle.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xff4da3ff));
    powerToggle.setToggleState (apvts.getRawParameterValue (ReviTapeLiteAudioProcessor::bypassParameterID)->load() < 0.5f, juce::dontSendNotification);
    powerToggle.onClick = [this]
    {
        const bool on = powerToggle.getToggleState();
        if (auto* param = audioProcessor.getValueTreeState().getParameter (ReviTapeLiteAudioProcessor::bypassParameterID))
        { param->beginChangeGesture(); param->setValueNotifyingHost (param->convertTo0to1 (on ? 0.0f : 1.0f)); param->endChangeGesture(); }
    };
    addAndMakeVisible (powerToggle);
    setupRotarySlider (mixSlider.slider, mixSlider.label, "Mix", 110, 20, true);
    setupRotarySlider (outputSlider.slider, outputSlider.label, "Output", 110, 20, true);
    mixAttachment = std::make_unique<SliderAttachment> (apvts, ReviTapeLiteAudioProcessor::mixParameterID, mixSlider.slider);
    outputAttachment = std::make_unique<SliderAttachment> (apvts, ReviTapeLiteAudioProcessor::outputParameterID, outputSlider.slider);
    // === PLUGIN-SPECIFIC: ReviTape Lite controls ===
    setupRotarySlider (driveSlider.slider, driveSlider.label, "Drive", 110, 20, true);
    setupRotarySlider (biasSlider.slider, biasSlider.label, "Bias", 110, 20, true);
    setupRotarySlider (wowSlider.slider, wowSlider.label, "Wow/Flutter", 110, 20, true);
    setupRotarySlider (noiseSlider.slider, noiseSlider.label, "Noise", 110, 20, true);
    driveAttachment = std::make_unique<SliderAttachment> (apvts, ReviTapeLiteAudioProcessor::driveParameterID, driveSlider.slider);
    biasAttachment = std::make_unique<SliderAttachment> (apvts, ReviTapeLiteAudioProcessor::biasParameterID, biasSlider.slider);
    wowAttachment = std::make_unique<SliderAttachment> (apvts, ReviTapeLiteAudioProcessor::wowParameterID, wowSlider.slider);
    noiseAttachment = std::make_unique<SliderAttachment> (apvts, ReviTapeLiteAudioProcessor::noiseParameterID, noiseSlider.slider);
    // Machine / Tape dropdowns: items come from the choice
    // parameters themselves so they can never drift from the DSP.
    auto setupChoiceBox = [this, &apvts] (juce::ComboBox& box, juce::Label& label, const juce::String& name, const char* parameterID)
    {
        label.setText (name, juce::dontSendNotification);
        label.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
        label.setJustificationType (juce::Justification::centredRight);
        addAndMakeVisible (label);
        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (parameterID)))
            for (int i = 0; i < choice->choices.size(); ++i) box.addItem (choice->choices[i], i + 1);
        addAndMakeVisible (box);
    };
    setupChoiceBox (machineBox, machineLabel, "Machine", ReviTapeLiteAudioProcessor::machineParameterID);
    setupChoiceBox (tapeBox, tapeLabel, "Tape", ReviTapeLiteAudioProcessor::tapeParameterID);
    machineAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, ReviTapeLiteAudioProcessor::machineParameterID, machineBox);
    tapeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, ReviTapeLiteAudioProcessor::tapeParameterID, tapeBox);
    setupSegmented (speedButtons, speedLabel, "Speed", { "7.5", "15", "30" }, ReviTapeLiteAudioProcessor::speedParameterID, 103, 3);
    refreshSegmented (speedButtons, ReviTapeLiteAudioProcessor::speedParameterID, 3);
    setupSegmented (calButtons, calLabel, "Cal", { "+3", "+6", "+9" }, ReviTapeLiteAudioProcessor::calParameterID, 107, 3);
    refreshSegmented (calButtons, ReviTapeLiteAudioProcessor::calParameterID, 3);
    // Tape Level meter + hint label under it.
    meterLabel.setText ("Tape Level", juce::dontSendNotification);
    meterLabel.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    meterLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (meterLabel);
    addAndMakeVisible (tapeMeter);
    meterHintLabel.setColour (juce::Label::textColourId, juce::Colours::grey);
    meterHintLabel.setFont (juce::FontOptions (11.0f));
    meterHintLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (meterHintLabel);
    // Initialise the hint for the current tape right away (the
    // timer refreshes it on tape changes; without this the hint
    // stayed blank until the first timer tick - visible in the
    // headless capture, where no timer runs).
    {
        const int tape = (int) apvts.getRawParameterValue (ReviTapeLiteAudioProcessor::tapeParameterID)->load();
        meterLastTape = tape;
        meterHintLabel.setText ("peaks to +" + juce::String (ReviTapeLiteAudioProcessor::tapeSweetTopDb (tape), 0)
                                    + ", ceiling +" + juce::String (ReviTapeLiteAudioProcessor::tapeCeilingDb (tape), 0),
                                juce::dontSendNotification);
    }
    versionLabel.setText ("v" + juce::String (ProjectInfo::versionString), juce::dontSendNotification);
    versionLabel.setFont (juce::FontOptions (11.0f));
    versionLabel.setJustificationType (juce::Justification::bottomRight);
    versionLabel.setColour (juce::Label::textColourId, juce::Colours::grey);
    addAndMakeVisible (versionLabel);
    setSize (680, 516); // window size - see the layout budget comment above
    startTimerHz (15);
}
ReviTapeLiteAudioProcessorEditor::~ReviTapeLiteAudioProcessorEditor() { stopTimer(); }
void ReviTapeLiteAudioProcessorEditor::setupRotarySlider (juce::Slider& slider, juce::Label& label, const juce::String& name, int tw, int th, bool)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, tw, th);
    slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffffb74d));
    slider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff3a3a3a));
    slider.setColour (juce::Slider::thumbColourId, juce::Colours::whitesmoke);
    slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::lightgrey);
    addAndMakeVisible (slider);
    label.setText (name, juce::dontSendNotification);
    label.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    label.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (label);
}
void ReviTapeLiteAudioProcessorEditor::timerCallback()
{
    const bool on = audioProcessor.getValueTreeState().getRawParameterValue (ReviTapeLiteAudioProcessor::bypassParameterID)->load() < 0.5f;
    if (powerToggle.getToggleState() != on) powerToggle.setToggleState (on, juce::dontSendNotification);
    updateABButtons();
    if (currentUserPresetName.isEmpty()) refreshPresetSelectionDisplay();
    // === PLUGIN-SPECIFIC: keep the segmented switches in sync with
    // the parameters (preset loads, A/B switching, automation) ===
    refreshSegmented (speedButtons, ReviTapeLiteAudioProcessor::speedParameterID, 3);
    refreshSegmented (calButtons, ReviTapeLiteAudioProcessor::calParameterID, 3);
    // Tape Level meter: push the ballistic values and, when the
    // tape changes, the guide values + hint text.
    {
        const int tape = (int) audioProcessor.getValueTreeState().getRawParameterValue (ReviTapeLiteAudioProcessor::tapeParameterID)->load();
        tapeMeter.setValues (audioProcessor.getTapeMeterLevelDb(), audioProcessor.getTapeMeterPeakDb(),
                             ReviTapeLiteAudioProcessor::tapeCeilingDb (tape), ReviTapeLiteAudioProcessor::tapeSweetTopDb (tape));
        if (tape != meterLastTape)
        {
            meterLastTape = tape;
            meterHintLabel.setText ("peaks to +" + juce::String (ReviTapeLiteAudioProcessor::tapeSweetTopDb (tape), 0)
                                        + ", ceiling +" + juce::String (ReviTapeLiteAudioProcessor::tapeCeilingDb (tape), 0),
                                    juce::dontSendNotification);
        }
    }
}
void ReviTapeLiteAudioProcessorEditor::setupSegmented (juce::TextButton* buttons, juce::Label& label, const juce::String& name,
                                                   const juce::StringArray& texts, const char* parameterID, int radioGroup, int count)
{
    label.setText (name, juce::dontSendNotification);
    label.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    label.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (label);
    for (int i = 0; i < count; ++i)
    {
        auto& b = buttons[i];
        b.setButtonText (texts[i]);
        b.setRadioGroupId (radioGroup);
        b.setClickingTogglesState (true);
        b.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3a3a40));
        b.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff4da3ff));
        b.setColour (juce::TextButton::textColourOffId, juce::Colours::lightgrey);
        b.setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        b.onClick = [this, parameterID, i]
        {
            if (auto* param = audioProcessor.getValueTreeState().getParameter (parameterID))
            { param->beginChangeGesture(); param->setValueNotifyingHost (param->convertTo0to1 ((float) i)); param->endChangeGesture(); }
        };
        addAndMakeVisible (b);
    }
}
void ReviTapeLiteAudioProcessorEditor::refreshSegmented (juce::TextButton* buttons, const char* parameterID, int count)
{
    const int idx = juce::jlimit (0, count - 1, (int) audioProcessor.getValueTreeState().getRawParameterValue (parameterID)->load());
    for (int i = 0; i < count; ++i)
        if (buttons[i].getToggleState() != (i == idx)) buttons[i].setToggleState (i == idx, juce::dontSendNotification);
}
namespace { constexpr int userPresetIdBase = 1000; constexpr int saveActionId = 9001; constexpr int deleteActionId = 9002; }
void ReviTapeLiteAudioProcessorEditor::rebuildPresetMenu()
{
    userPresetNames = audioProcessor.getUserPresetNames();
    presetBox.clear (juce::dontSendNotification);
    for (int i = 0; i < factoryPresetNames.size(); ++i) presetBox.addItem (factoryPresetNames[i], i + 1);
    if (! userPresetNames.isEmpty()) { presetBox.addSeparator(); presetBox.addSectionHeading ("User Presets"); for (int i = 0; i < userPresetNames.size(); ++i) presetBox.addItem ("User: " + userPresetNames[i], userPresetIdBase + i); }
    presetBox.addSeparator();
    presetBox.addItem ("Save Current as User Preset...", saveActionId);
    presetBox.addItem ("Delete User Preset...", deleteActionId);
    refreshPresetSelectionDisplay();
}
void ReviTapeLiteAudioProcessorEditor::refreshPresetSelectionDisplay()
{
    int wantedId = 0;
    if (currentUserPresetName.isNotEmpty()) { const int idx = userPresetNames.indexOf (currentUserPresetName); if (idx >= 0) wantedId = userPresetIdBase + idx; else currentUserPresetName.clear(); }
    if (wantedId == 0) { const int fi = (int) audioProcessor.getValueTreeState().getRawParameterValue (ReviTapeLiteAudioProcessor::presetParameterID)->load(); wantedId = juce::jlimit (0, factoryPresetNames.size() - 1, fi) + 1; }
    if (presetBox.getSelectedId() != wantedId) presetBox.setSelectedId (wantedId, juce::dontSendNotification);
}
void ReviTapeLiteAudioProcessorEditor::handlePresetSelection()
{
    const int id = presetBox.getSelectedId();
    if (id >= 1 && id <= factoryPresetNames.size()) { currentUserPresetName.clear(); if (auto* param = audioProcessor.getValueTreeState().getParameter (ReviTapeLiteAudioProcessor::presetParameterID)) { param->beginChangeGesture(); param->setValueNotifyingHost (param->convertTo0to1 ((float) (id - 1))); param->endChangeGesture(); } return; }
    if (id >= userPresetIdBase && id < userPresetIdBase + userPresetNames.size()) { const auto name = userPresetNames[id - userPresetIdBase]; if (audioProcessor.loadUserPreset (name)) currentUserPresetName = name; refreshPresetSelectionDisplay(); return; }
    if (id == saveActionId) { saveUserPresetFlow(); return; }
    if (id == deleteActionId) { deleteUserPresetFlow(); return; }
}
void ReviTapeLiteAudioProcessorEditor::saveUserPresetFlow()
{
    auto* window = new juce::AlertWindow ("Save User Preset", "Enter a name for the current settings:", juce::AlertWindow::NoIcon);
    window->addTextEditor ("name", currentUserPresetName);
    window->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    window->enterModalState (true, juce::ModalCallbackFunction::create ([this, window] (int result)
    {
        if (result != 1) { refreshPresetSelectionDisplay(); return; }
        const auto name = keisoplug::sanitiseUserPresetName (window->getTextEditorContents ("name"));
        if (name.isEmpty()) { refreshPresetSelectionDisplay(); return; }
        auto doSave = [this, name] { if (audioProcessor.saveUserPreset (name)) currentUserPresetName = name; rebuildPresetMenu(); };
        if (audioProcessor.userPresetExists (name) && name != currentUserPresetName)
            juce::AlertWindow::showOkCancelBox (juce::AlertWindow::QuestionIcon, "Overwrite User Preset?", "A user preset named \"" + name + "\" already exists. Overwrite it?", "Overwrite", "Cancel", nullptr, juce::ModalCallbackFunction::create ([this, doSave] (int c) { if (c == 1) doSave(); else refreshPresetSelectionDisplay(); }));
        else doSave();
    }), true);
}
void ReviTapeLiteAudioProcessorEditor::deleteUserPresetFlow()
{
    if (userPresetNames.isEmpty()) { juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::InfoIcon, "Delete User Preset", "There are no user presets to delete."); refreshPresetSelectionDisplay(); return; }
    auto* window = new juce::AlertWindow ("Delete User Preset", "Choose the user preset to delete:", juce::AlertWindow::NoIcon);
    window->addComboBox ("presetList", userPresetNames);
    if (currentUserPresetName.isNotEmpty()) if (auto* box = window->getComboBoxComponent ("presetList")) box->setSelectedItemIndex (userPresetNames.indexOf (currentUserPresetName), juce::dontSendNotification);
    window->addButton ("Delete", 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    window->enterModalState (true, juce::ModalCallbackFunction::create ([this, window] (int result)
    {
        if (result != 1) { refreshPresetSelectionDisplay(); return; }
        juce::String name;
        if (auto* box = window->getComboBoxComponent ("presetList")) { const int idx = box->getSelectedItemIndex(); if (idx >= 0 && idx < userPresetNames.size()) name = userPresetNames[idx]; }
        if (name.isEmpty()) { refreshPresetSelectionDisplay(); return; }
        juce::AlertWindow::showOkCancelBox (juce::AlertWindow::WarningIcon, "Delete User Preset?", "Delete the user preset \"" + name + "\"? This cannot be undone.", "Delete", "Cancel", nullptr, juce::ModalCallbackFunction::create ([this, name] (int c) { if (c == 1) { audioProcessor.deleteUserPreset (name); if (currentUserPresetName == name) currentUserPresetName.clear(); } rebuildPresetMenu(); }));
    }), true);
}
void ReviTapeLiteAudioProcessorEditor::updateABButtons()
{
    const bool aActive = audioProcessor.getActiveABSlot() == 0;
    if (abButtonA.getToggleState() != aActive) abButtonA.setToggleState (aActive, juce::dontSendNotification);
    if (abButtonB.getToggleState() == aActive) abButtonB.setToggleState (! aActive, juce::dontSendNotification);
}
void ReviTapeLiteAudioProcessorEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colour (0xff202024)); }
void ReviTapeLiteAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (16); // 648 wide, 484 high at 680x516
    titleLabel.setBounds (area.removeFromTop (30)); area.removeFromTop (6);
    auto selectorRow = area.removeFromTop (28);
    powerToggle.setBounds (selectorRow.removeFromRight (76)); selectorRow.removeFromRight (8);
    abButtonB.setBounds (selectorRow.removeFromRight (26)); selectorRow.removeFromRight (4);
    abCopyButton.setBounds (selectorRow.removeFromRight (28)); selectorRow.removeFromRight (4);
    abButtonA.setBounds (selectorRow.removeFromRight (26)); selectorRow.removeFromRight (8);
    presetLabel.setBounds (selectorRow.removeFromLeft (56)); selectorRow.removeFromLeft (6);
    presetBox.setBounds (selectorRow.removeFromLeft (200));
    area.removeFromTop (8);
    // === PLUGIN-SPECIFIC: combo row (Machine / Tape dropdowns) ===
    {
        auto comboRow = area.removeFromTop (28);
        machineLabel.setBounds (comboRow.removeFromLeft (64));
        machineBox.setBounds (comboRow.removeFromLeft (250));
        comboRow.removeFromLeft (12);
        tapeLabel.setBounds (comboRow.removeFromLeft (46));
        tapeBox.setBounds (comboRow.removeFromLeft (250));
    }
    area.removeFromTop (6);
    // Segmented rows: label 70 + buttons + gaps (see budget).
    auto layoutSegmentedRow = [] (juce::Rectangle<int> row, juce::Label& label, juce::TextButton* buttons, int count, int cellWidth, int labelWidth = 70)
    {
        label.setBounds (row.removeFromLeft (labelWidth));
        for (int i = 0; i < count; ++i) { buttons[i].setBounds (row.removeFromLeft (cellWidth)); if (i < count - 1) row.removeFromLeft (6); }
    };
    layoutSegmentedRow (area.removeFromTop (30), speedLabel, speedButtons, 3, 186); area.removeFromTop (4);
    layoutSegmentedRow (area.removeFromTop (30), calLabel, calButtons, 3, 186);
    area.removeFromTop (6);
    // Tape Level meter block: label + bar, hint below.
    {
        auto meterRow = area.removeFromTop (20);
        meterLabel.setBounds (meterRow.removeFromLeft (90));
        tapeMeter.setBounds (meterRow);
    }
    area.removeFromTop (2);
    {
        auto hintRow = area.removeFromTop (14);
        hintRow.removeFromLeft (90);
        meterHintLabel.setBounds (hintRow);
    }
    area.removeFromTop (6);
    // Knob row A: Drive / Bias / Wow-Flutter / Noise, 4 columns
    // across 648 (162 each).
    auto rowA = area.removeFromTop (130);
    {
        const int knobA = rowA.getWidth() / 4; // 162
        int idx = 0;
        for (auto* item : { &driveSlider, &biasSlider, &wowSlider, &noiseSlider })
        {
            auto col = (idx < 3) ? rowA.removeFromLeft (knobA) : rowA;
            item->label.setBounds (col.removeFromTop (20)); item->slider.setBounds (col.removeFromTop (110));
            ++idx;
        }
    }
    area.removeFromTop (6);
    // Knob row B: Mix / Output in the first two columns of the
    // same 4-column grid (same knob size as row A).
    auto rowB = area.removeFromTop (130);
    {
        const int knobB = rowB.getWidth() / 4; // 162
        int idx = 0;
        for (auto* item : { &mixSlider, &outputSlider })
        {
            auto col = rowB.removeFromLeft (knobB);
            item->label.setBounds (col.removeFromTop (20)); item->slider.setBounds (col.removeFromTop (110));
            ++idx;
        }
        juce::ignoreUnused (idx);
    }
    versionLabel.setBounds (getWidth() - 8 - 70, getHeight() - 16, 70, 14);
}
