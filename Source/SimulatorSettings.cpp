#include "SimulatorSettings.h"

#include "DeviceInquiry.h"

namespace
{
    constexpr const char* kKeyProfileId = "synthProfileId";
    constexpr const char* kKeyProfileIdsV2 = "synthProfileIdsV2";
    constexpr const char* kKeyFirmware = "firmwareVersion";
    constexpr const char* kKeyMidiToId = "midiToIdentifier";
    constexpr const char* kKeyMidiFromId = "midiFromIdentifier";
    constexpr const char* kKeyMidiPortsLocalReferential = "midiPortsLocalReferential";
    constexpr const char* kKeyEnabledInputs = "enabledInputIds";
    constexpr const char* kKeyEnabledOutputs = "enabledOutputIds";
    constexpr const char* kKeyHasPortFilter = "hasPortFilter";

    int migrateProfileComboId(juce::PropertiesFile& props)
    {
        int storedProfileId = props.getIntValue(kKeyProfileId, SynthProfile::kComboMatrix1000);
        if (props.getBoolValue(kKeyProfileIdsV2, false))
            return storedProfileId;

        storedProfileId = SynthProfile::migrateLegacyProfileComboId(storedProfileId);
        props.setValue(kKeyProfileId, storedProfileId);
        props.setValue(kKeyProfileIdsV2, true);
        props.saveIfNeeded();
        return storedProfileId;
    }

    juce::String loadFirmware(juce::PropertiesFile& props)
    {
        const auto rawFirmware = props.getValue(kKeyFirmware, DeviceInquiry::kDefaultFirmwareDigits);
        const auto firmware = DeviceInquiry::normalizeFirmwareDigits(rawFirmware);
        if (firmware != rawFirmware)
            props.setValue(kKeyFirmware, firmware);
        return firmware;
    }

    void migratePortReferential(juce::PropertiesFile& props, SimulatorSettingsState& state)
    {
        state.midiToId = props.getValue(kKeyMidiToId);
        state.midiFromId = props.getValue(kKeyMidiFromId);
        if (props.getBoolValue(kKeyMidiPortsLocalReferential, false))
            return;

        // Legacy prefs stored synth-centric IDs (From=output, To=input).
        std::swap(state.midiFromId, state.midiToId);
        props.setValue(kKeyMidiPortsLocalReferential, true);
        props.setValue(kKeyMidiToId, state.midiToId);
        props.setValue(kKeyMidiFromId, state.midiFromId);
        props.saveIfNeeded();
    }

    void loadEnabledIds(juce::PropertiesFile& props, SimulatorSettingsState& state)
    {
        state.hasPortFilter = props.getBoolValue(kKeyHasPortFilter, false);
        if (! state.hasPortFilter)
            return;

        state.enabledInputIds = juce::StringArray::fromTokens(
            props.getValue(kKeyEnabledInputs), "\n", "");
        state.enabledOutputIds = juce::StringArray::fromTokens(
            props.getValue(kKeyEnabledOutputs), "\n", "");
        state.enabledInputIds.removeEmptyStrings();
        state.enabledOutputIds.removeEmptyStrings();
    }
}

SimulatorSettingsState SimulatorSettings::load(juce::PropertiesFile& props)
{
    SimulatorSettingsState state;
    state.profileComboId = migrateProfileComboId(props);
    state.firmware = loadFirmware(props);
    migratePortReferential(props, state);
    loadEnabledIds(props, state);
    return state;
}

void SimulatorSettings::save(juce::PropertiesFile& props, const SimulatorSettingsState& state)
{
    props.setValue(kKeyProfileId, state.profileComboId);
    props.setValue(kKeyProfileIdsV2, true);
    props.setValue(kKeyFirmware, DeviceInquiry::normalizeFirmwareDigits(state.firmware));
    props.setValue(kKeyMidiToId, state.midiToId);
    props.setValue(kKeyMidiFromId, state.midiFromId);
    props.setValue(kKeyMidiPortsLocalReferential, true);
    props.setValue(kKeyHasPortFilter, state.hasPortFilter);
    props.setValue(kKeyEnabledInputs, state.enabledInputIds.joinIntoString("\n"));
    props.setValue(kKeyEnabledOutputs, state.enabledOutputIds.joinIntoString("\n"));
    props.saveIfNeeded();
}
