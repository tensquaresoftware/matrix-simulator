#pragma once

#include <juce_data_structures/juce_data_structures.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "MidiSession.h"

struct SimulatorSettingsState;

class SimulatorMainComponent final : public juce::Component,
                                     private juce::ComboBox::Listener,
                                     private juce::TextEditor::Listener,
                                     private juce::Timer
{
public:
    explicit SimulatorMainComponent(juce::ApplicationProperties& appProperties);
    ~SimulatorMainComponent() override;

    void showMidiPortFilter();
    void resized() override;

private:
    juce::PropertiesFile* settings() const;

    void setupControls();
    void setupProfileControls();
    void setupFirmwareControls();
    void setupPortControls();
    void setupLogControls();

    void loadSettings();
    void applyLoadedSettings(const SimulatorSettingsState& state);
    void saveSettings();

    void timerCallback() override;
    void comboBoxChanged(juce::ComboBox* box) override;
    void textEditorTextChanged(juce::TextEditor& editor) override;
    void textEditorReturnKeyPressed(juce::TextEditor& editor) override;
    void textEditorFocusLost(juce::TextEditor& editor) override;

    void refreshPortLists(bool reopen = true);
    void fillPortCombos();
    void selectSavedPorts();
    static void selectByIdentifier(juce::ComboBox& box,
                                   const juce::Array<juce::MidiDeviceInfo>& filtered,
                                   const juce::String& identifier);
    void openSelectedPorts();
    void warnIfSharedDisplayName();
    void appendLog(const juce::String& line);

    juce::ApplicationProperties& appProperties_;
    MidiSession midiSession_;

    juce::Label profileLabel_;
    juce::ComboBox profileBox_;
    juce::Label versionLabel_;
    juce::TextEditor versionEditor_;
    juce::Label midiToLabel_;
    juce::ComboBox midiToBox_;
    juce::Label midiFromLabel_;
    juce::ComboBox midiFromBox_;
    juce::TextButton refreshButton_;
    juce::TextButton clearLogsButton_;
    juce::Label appVersionLabel_;
    juce::Label logLabel_;
    juce::TextEditor logEditor_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SimulatorMainComponent)
};
