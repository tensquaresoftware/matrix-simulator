#pragma once

#include <functional>

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_gui_basics/juce_gui_basics.h>

/** Options panel: checkboxes to enable which MIDI ports appear in the main combos. */
class MidiPortSupportComponent final : public juce::Component
{
public:
    MidiPortSupportComponent(juce::StringArray& enabledInputIds,
                             juce::StringArray& enabledOutputIds,
                             std::function<void()> onChanged);

    void rebuild();
    void resized() override;

private:
    void addPortToggles(const juce::Array<juce::MidiDeviceInfo>& devices,
                        juce::OwnedArray<juce::ToggleButton>& toggles,
                        juce::Component& list,
                        juce::StringArray& enabledIds);

    juce::StringArray& enabledInputIds_;
    juce::StringArray& enabledOutputIds_;
    std::function<void()> onChanged_;

    juce::Label inputsHeading_;
    juce::Label outputsHeading_;
    juce::Viewport inputsViewport_;
    juce::Viewport outputsViewport_;
    juce::Component inputsList_;
    juce::Component outputsList_;
    juce::OwnedArray<juce::ToggleButton> inputToggles_;
    juce::OwnedArray<juce::ToggleButton> outputToggles_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MidiPortSupportComponent)
};
