#include <utility>

#include "MidiPortSupportComponent.h"

namespace
{
    constexpr int kToggleWidth = 440;
    constexpr int kToggleHeight = 24;
    constexpr int kToggleRow = 26;
    constexpr int kPanelWidth = 480;
    constexpr int kPanelHeight = 420;
    constexpr float kHeadingFont = 14.0f;
    constexpr int kPad = 12;
    constexpr int kHeadingH = 22;
    constexpr int kHeadingGap = 4;
    constexpr int kMinViewH = 40;
    constexpr int kMinOutputsView = 80;
}

MidiPortSupportComponent::MidiPortSupportComponent(juce::StringArray& enabledInputIds,
                                                   juce::StringArray& enabledOutputIds,
                                                   std::function<void()> onChanged)
    : enabledInputIds_(enabledInputIds)
    , enabledOutputIds_(enabledOutputIds)
    , onChanged_(std::move(onChanged))
{
    inputsHeading_.setText("Active MIDI inputs", juce::dontSendNotification);
    inputsHeading_.setFont(juce::FontOptions(kHeadingFont).withStyle("Bold"));
    addAndMakeVisible(inputsHeading_);

    outputsHeading_.setText("Active MIDI outputs", juce::dontSendNotification);
    outputsHeading_.setFont(juce::FontOptions(kHeadingFont).withStyle("Bold"));
    addAndMakeVisible(outputsHeading_);

    addAndMakeVisible(inputsViewport_);
    addAndMakeVisible(outputsViewport_);
    inputsViewport_.setViewedComponent(&inputsList_, false);
    outputsViewport_.setViewedComponent(&outputsList_, false);

    rebuild();
    setSize(kPanelWidth, kPanelHeight);
}

void MidiPortSupportComponent::rebuild()
{
    inputToggles_.clear();
    outputToggles_.clear();
    addPortToggles(juce::MidiInput::getAvailableDevices(),
                   inputToggles_,
                   inputsList_,
                   enabledInputIds_);
    addPortToggles(juce::MidiOutput::getAvailableDevices(),
                   outputToggles_,
                   outputsList_,
                   enabledOutputIds_);
}

void MidiPortSupportComponent::addPortToggles(const juce::Array<juce::MidiDeviceInfo>& devices,
                                              juce::OwnedArray<juce::ToggleButton>& toggles,
                                              juce::Component& list,
                                              juce::StringArray& enabledIds)
{
    int y = 0;
    for (const auto& device : devices)
    {
        auto* toggle = toggles.add(new juce::ToggleButton(device.name));
        toggle->setToggleState(enabledIds.contains(device.identifier),
                               juce::dontSendNotification);
        const auto id = device.identifier;
        auto* ids = &enabledIds;
        toggle->onClick = [this, id, toggle, ids]
        {
            if (toggle->getToggleState())
                ids->addIfNotAlreadyThere(id);
            else
                ids->removeString(id);
            if (onChanged_ != nullptr)
                onChanged_();
        };
        list.addAndMakeVisible(toggle);
        toggle->setBounds(0, y, kToggleWidth, kToggleHeight);
        y += kToggleRow;
    }
    list.setSize(kToggleWidth, juce::jmax(y, kToggleHeight));
}

void MidiPortSupportComponent::resized()
{
    constexpr int kEm = 14;
    constexpr int kGapBeforeOutputs = 2 * kEm;

    auto area = getLocalBounds().reduced(kPad);
    inputsHeading_.setBounds(area.removeFromTop(kHeadingH));
    area.removeFromTop(kHeadingGap);

    const int outputsHeaderBlock = kHeadingH + kHeadingGap;
    const int reservedBelow = kGapBeforeOutputs + outputsHeaderBlock + kMinOutputsView;
    const int inputsViewH = juce::jlimit(kMinViewH,
                                         juce::jmax(kMinViewH, area.getHeight() - reservedBelow),
                                         inputsList_.getHeight());
    inputsViewport_.setBounds(area.removeFromTop(inputsViewH));
    area.removeFromTop(kGapBeforeOutputs);
    outputsHeading_.setBounds(area.removeFromTop(kHeadingH));
    area.removeFromTop(kHeadingGap);
    outputsViewport_.setBounds(area);
}
