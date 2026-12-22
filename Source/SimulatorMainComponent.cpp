#include "SimulatorMainComponent.h"

#include "DeviceInquiry.h"
#include "MidiPortIdentity.h"
#include "MidiPortSupportComponent.h"
#include "SimulatorSettings.h"
#include "SynthProfile.h"

namespace
{
    constexpr int kNoneComboId = 1;
    constexpr int kFirstDeviceComboIndex = 1;
    constexpr int kTimerMs = 2000;
    constexpr int kPad = 12;
    constexpr int kLabelH = 18;
    constexpr int kFieldH = 28;
    constexpr int kGapUnderField = 14;
    constexpr int kRefreshW = 140;
    constexpr int kClearLogsW = 120;
    constexpr int kButtonGap = 8;
    constexpr int kLogGap = 12;
    constexpr int kLogLabelH = 20;
}

SimulatorMainComponent::SimulatorMainComponent(juce::ApplicationProperties& appProperties)
    : appProperties_(appProperties)
{
    midiSession_.setLogSink([this] (const juce::String& line) { appendLog(line); });
    setupControls();
    loadSettings();
    refreshPortLists(true);
    appendLog("Ready.");
    startTimer(kTimerMs);
}

SimulatorMainComponent::~SimulatorMainComponent()
{
    stopTimer();
    saveSettings();
    midiSession_.closePorts();
}

void SimulatorMainComponent::showMidiPortFilter()
{
    auto* panel = new MidiPortSupportComponent(
        midiSession_.enabledInputIds(),
        midiSession_.enabledOutputIds(),
        [safeThis = juce::Component::SafePointer<SimulatorMainComponent>(this)]
        {
            if (safeThis == nullptr)
                return;
            safeThis->midiSession_.setHasPortFilter(true);
            safeThis->refreshPortLists(true);
            safeThis->saveSettings();
        });

    juce::DialogWindow::LaunchOptions options;
    options.content.setOwned(panel);
    options.dialogTitle = "Active MIDI Ports";
    options.dialogBackgroundColour = findColour(juce::ResizableWindow::backgroundColourId);
    options.escapeKeyTriggersCloseButton = true;
    options.useNativeTitleBar = false;
    options.resizable = true;
    options.launchAsync();
}

juce::PropertiesFile* SimulatorMainComponent::settings() const
{
    return appProperties_.getUserSettings();
}

void SimulatorMainComponent::setupControls()
{
    setupProfileControls();
    setupFirmwareControls();
    setupPortControls();
    setupLogControls();
}

void SimulatorMainComponent::setupProfileControls()
{
    profileLabel_.setText("Synth Profile", juce::dontSendNotification);
    profileLabel_.attachToComponent(&profileBox_, false);
    addAndMakeVisible(profileLabel_);

    using Profile = SynthProfile::DeviceProfile;
    profileBox_.addItem(SynthProfile::profileLabel(Profile::kMatrix1000),
                        SynthProfile::kComboMatrix1000);
    profileBox_.addItem(SynthProfile::profileLabel(Profile::kMatrix6Realistic),
                        SynthProfile::kComboMatrix6Realistic);
    profileBox_.addItem(SynthProfile::profileLabel(Profile::kMatrix6Provisional),
                        SynthProfile::kComboMatrix6Provisional);
    profileBox_.addItem(SynthProfile::profileLabel(Profile::kUnknownDevice),
                        SynthProfile::kComboUnknownDevice);
    profileBox_.setSelectedId(SynthProfile::kComboMatrix1000, juce::dontSendNotification);
    profileBox_.addListener(this);
    addAndMakeVisible(profileBox_);
}

void SimulatorMainComponent::setupFirmwareControls()
{
    versionLabel_.setText("Firmware (4 digits)", juce::dontSendNotification);
    versionLabel_.attachToComponent(&versionEditor_, false);
    addAndMakeVisible(versionLabel_);

    versionEditor_.setText(DeviceInquiry::kDefaultFirmwareDigits, juce::dontSendNotification);
    versionEditor_.setInputRestrictions(DeviceInquiry::kMaxFirmwareDigits, "0123456789");
    versionEditor_.addListener(this);
    addAndMakeVisible(versionEditor_);
}

void SimulatorMainComponent::setupPortControls()
{
    midiFromLabel_.setText("MIDI From", juce::dontSendNotification);
    midiFromLabel_.attachToComponent(&midiFromBox_, false);
    addAndMakeVisible(midiFromLabel_);
    midiFromBox_.addListener(this);
    addAndMakeVisible(midiFromBox_);

    midiToLabel_.setText("MIDI To", juce::dontSendNotification);
    midiToLabel_.attachToComponent(&midiToBox_, false);
    addAndMakeVisible(midiToLabel_);
    midiToBox_.addListener(this);
    addAndMakeVisible(midiToBox_);

    refreshButton_.setButtonText("Refresh Ports");
    refreshButton_.onClick = [this] { refreshPortLists(); };
    addAndMakeVisible(refreshButton_);
}

void SimulatorMainComponent::setupLogControls()
{
    clearLogsButton_.setButtonText("Clear Logs");
    clearLogsButton_.onClick = [this] { logEditor_.clear(); };
    addAndMakeVisible(clearLogsButton_);

    appVersionLabel_.setText("(App v" JUCE_APPLICATION_VERSION_STRING ")",
                             juce::dontSendNotification);
    appVersionLabel_.setJustificationType(juce::Justification::centredRight);
    appVersionLabel_.setInterceptsMouseClicks(false, false);
    addAndMakeVisible(appVersionLabel_);

    logLabel_.setText("Status", juce::dontSendNotification);
    addAndMakeVisible(logLabel_);

    logEditor_.setMultiLine(true);
    logEditor_.setReadOnly(true);
    logEditor_.setCaretVisible(false);
    addAndMakeVisible(logEditor_);
}

void SimulatorMainComponent::loadSettings()
{
    auto* props = settings();
    if (props == nullptr)
        return;

    applyLoadedSettings(SimulatorSettings::load(*props));
    midiSession_.rememberAvailableDevices();
}

void SimulatorMainComponent::applyLoadedSettings(const SimulatorSettingsState& state)
{
    const auto profile = SynthProfile::profileFromComboId(state.profileComboId);
    profileBox_.setSelectedId(SynthProfile::comboIdFromProfile(profile),
                              juce::dontSendNotification);
    midiSession_.setProfile(profile);

    versionEditor_.setText(state.firmware, juce::dontSendNotification);
    midiSession_.setFirmwareVersion(state.firmware);

    midiSession_.setSavedFromId(state.midiFromId);
    midiSession_.setSavedToId(state.midiToId);
    midiSession_.setHasPortFilter(state.hasPortFilter);
    if (state.hasPortFilter)
    {
        midiSession_.enabledInputIds() = state.enabledInputIds;
        midiSession_.enabledOutputIds() = state.enabledOutputIds;
        return;
    }

    midiSession_.seedEnabledFromAvailableDevices();
}

void SimulatorMainComponent::saveSettings()
{
    auto* props = settings();
    if (props == nullptr)
        return;

    SimulatorSettingsState state;
    state.profileComboId = profileBox_.getSelectedId();
    state.firmware = versionEditor_.getText();
    state.midiFromId = midiSession_.savedFromId();
    state.midiToId = midiSession_.savedToId();
    state.hasPortFilter = midiSession_.hasPortFilter();
    state.enabledInputIds = midiSession_.enabledInputIds();
    state.enabledOutputIds = midiSession_.enabledOutputIds();
    SimulatorSettings::save(*props, state);
}

void SimulatorMainComponent::timerCallback()
{
    refreshPortLists(false);
}

void SimulatorMainComponent::resized()
{
    auto area = getLocalBounds().reduced(kPad);
    area.removeFromTop(kLabelH);
    profileBox_.setBounds(area.removeFromTop(kFieldH));
    area.removeFromTop(kGapUnderField + kLabelH);
    versionEditor_.setBounds(area.removeFromTop(kFieldH));
    area.removeFromTop(kGapUnderField + kLabelH);
    midiFromBox_.setBounds(area.removeFromTop(kFieldH));
    area.removeFromTop(kGapUnderField + kLabelH);
    midiToBox_.setBounds(area.removeFromTop(kFieldH));
    area.removeFromTop(kGapUnderField);
    {
        auto row = area.removeFromTop(kFieldH);
        refreshButton_.setBounds(row.removeFromLeft(kRefreshW));
        row.removeFromLeft(kButtonGap);
        clearLogsButton_.setBounds(row.removeFromLeft(kClearLogsW));
        row.removeFromLeft(kButtonGap);
        appVersionLabel_.setBounds(row);
    }
    area.removeFromTop(kLogGap);
    logLabel_.setBounds(area.removeFromTop(kLogLabelH));
    logEditor_.setBounds(area);
}

void SimulatorMainComponent::comboBoxChanged(juce::ComboBox* box)
{
    if (box == &profileBox_)
    {
        const auto profile = SynthProfile::profileFromComboId(profileBox_.getSelectedId());
        midiSession_.setProfile(profile);
        appendLog("Synth Profile set to " + SynthProfile::profileLabel(profile));
        saveSettings();
        return;
    }

    if (box == &midiToBox_ || box == &midiFromBox_)
    {
        openSelectedPorts();
        saveSettings();
    }
}

void SimulatorMainComponent::textEditorTextChanged(juce::TextEditor& editor)
{
    if (&editor != &versionEditor_)
        return;

    // Keep last committed value while the field is empty mid-edit.
    const auto digits = DeviceInquiry::extractFirmwareDigits(versionEditor_.getText());
    if (digits.isEmpty())
        return;

    midiSession_.setFirmwareVersion(digits);
}

void SimulatorMainComponent::textEditorReturnKeyPressed(juce::TextEditor& editor)
{
    textEditorFocusLost(editor);
}

void SimulatorMainComponent::textEditorFocusLost(juce::TextEditor& editor)
{
    if (&editor != &versionEditor_)
        return;

    const auto version = DeviceInquiry::normalizeFirmwareDigits(versionEditor_.getText());
    versionEditor_.setText(version, juce::dontSendNotification);
    midiSession_.setFirmwareVersion(version);
    appendLog("Firmware version set to \"" + version + "\"");
    saveSettings();
}

void SimulatorMainComponent::refreshPortLists(bool reopen)
{
    midiSession_.refreshDeviceLists();
    fillPortCombos();
    selectSavedPorts();

    if (reopen)
    {
        openSelectedPorts();
        return;
    }

    const bool uiWantsInput = midiFromBox_.getSelectedId() > kNoneComboId;
    const bool uiWantsOutput = midiToBox_.getSelectedId() > kNoneComboId;
    if (midiSession_.inputIsOpen() != uiWantsInput
        || midiSession_.outputIsOpen() != uiWantsOutput)
        openSelectedPorts();
}

void SimulatorMainComponent::fillPortCombos()
{
    midiToBox_.clear(juce::dontSendNotification);
    midiFromBox_.clear(juce::dontSendNotification);
    midiToBox_.addItem("(none)", kNoneComboId);
    midiFromBox_.addItem("(none)", kNoneComboId);

    int nextFromId = kNoneComboId + 1;
    for (const auto& device : midiSession_.filteredInputs())
        midiFromBox_.addItem(device.name, nextFromId++);

    int nextToId = kNoneComboId + 1;
    for (const auto& device : midiSession_.filteredOutputs())
        midiToBox_.addItem(device.name, nextToId++);
}

void SimulatorMainComponent::selectSavedPorts()
{
    selectByIdentifier(midiFromBox_, midiSession_.filteredInputs(), midiSession_.savedFromId());
    selectByIdentifier(midiToBox_, midiSession_.filteredOutputs(), midiSession_.savedToId());
}

void SimulatorMainComponent::selectByIdentifier(juce::ComboBox& box,
                                                const juce::Array<juce::MidiDeviceInfo>& filtered,
                                                const juce::String& identifier)
{
    if (identifier.isEmpty())
    {
        box.setSelectedId(kNoneComboId, juce::dontSendNotification);
        return;
    }

    const int index = MidiPortIdentity::indexOfIdentifier(MidiSession::identifiersOf(filtered),
                                                          identifier);
    if (index >= 0)
    {
        box.setSelectedItemIndex(index + kFirstDeviceComboIndex, juce::dontSendNotification);
        return;
    }

    box.setSelectedId(kNoneComboId, juce::dontSendNotification);
}

void SimulatorMainComponent::openSelectedPorts()
{
    const int fromIndex = midiFromBox_.getSelectedItemIndex() - kFirstDeviceComboIndex;
    const int toIndex = midiToBox_.getSelectedItemIndex() - kFirstDeviceComboIndex;
    midiSession_.openFromSelection(fromIndex, toIndex);
    if (midiSession_.inputIsOpen())
        selectByIdentifier(midiFromBox_, midiSession_.filteredInputs(), midiSession_.savedFromId());
    if (midiSession_.outputIsOpen())
        selectByIdentifier(midiToBox_, midiSession_.filteredOutputs(), midiSession_.savedToId());
    warnIfSharedDisplayName();
}

void SimulatorMainComponent::warnIfSharedDisplayName()
{
    const bool sameName = midiToBox_.getText() == midiFromBox_.getText()
                          && midiFromBox_.getSelectedId() > kNoneComboId;
    if (midiSession_.bothPortsOpen() && sameName)
        appendLog("Warning: same display name for To and From - prefer distinct IAC endpoints.");
}

void SimulatorMainComponent::appendLog(const juce::String& line)
{
    const auto stamp = juce::Time::getCurrentTime().toString(false, true, true, true);
    logEditor_.moveCaretToEnd();
    logEditor_.insertTextAtCaret("[" + stamp + "] " + line + "\n");
    logEditor_.moveCaretToEnd();
}
