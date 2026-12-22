#pragma once

#include <juce_data_structures/juce_data_structures.h>

#include "DeviceInquiry.h"
#include "SynthProfile.h"

/** Persisted simulator prefs, including one-shot migrations. */
struct SimulatorSettingsState
{
    int profileComboId = SynthProfile::kComboMatrix1000;
    juce::String firmware { DeviceInquiry::kDefaultFirmwareDigits };
    juce::String midiFromId;
    juce::String midiToId;
    bool hasPortFilter = false;
    juce::StringArray enabledInputIds;
    juce::StringArray enabledOutputIds;
};

namespace SimulatorSettings
{
    SimulatorSettingsState load(juce::PropertiesFile& props);
    void save(juce::PropertiesFile& props, const SimulatorSettingsState& state);
}
