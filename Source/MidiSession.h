#pragma once

#include <atomic>
#include <functional>
#include <memory>

#include <juce_audio_devices/juce_audio_devices.h>

#include "DeviceInquiry.h"
#include "SynthProfile.h"

/** MIDI From / To ports, IAC reconnect, and inbound SysEx replies. */
class MidiSession final : private juce::MidiInputCallback
{
public:
    MidiSession();
    ~MidiSession() override;

    void setLogSink(std::function<void(const juce::String&)> logSink);

    void setProfile(SynthProfile::DeviceProfile profile);
    void setFirmwareVersion(const juce::String& version);

    void setHasPortFilter(bool enabled);
    bool hasPortFilter() const { return hasPortFilter_; }

    juce::StringArray& enabledInputIds() { return enabledInputIds_; }
    juce::StringArray& enabledOutputIds() { return enabledOutputIds_; }

    void seedEnabledFromAvailableDevices();
    void rememberAvailableDevices();
    void refreshDeviceLists();
    static juce::StringArray identifiersOf(const juce::Array<juce::MidiDeviceInfo>& devices);

    const juce::Array<juce::MidiDeviceInfo>& filteredInputs() const { return filteredInputs_; }
    const juce::Array<juce::MidiDeviceInfo>& filteredOutputs() const { return filteredOutputs_; }

    juce::String savedFromId() const { return savedMidiFromId_; }
    juce::String savedToId() const { return savedMidiToId_; }
    void setSavedFromId(const juce::String& identifier) { savedMidiFromId_ = identifier; }
    void setSavedToId(const juce::String& identifier) { savedMidiToId_ = identifier; }
    void swapSavedPortIds();

    void openFromSelection(int fromFilteredIndex, int toFilteredIndex);
    void closePorts();
    bool inputIsOpen() const { return midiInput_ != nullptr; }
    bool outputIsOpen() const;
    bool bothPortsOpen() const;

private:
    struct ReplyState
    {
        SynthProfile::DeviceProfile profile { SynthProfile::DeviceProfile::kMatrix1000 };
        juce::String version { DeviceInquiry::kDefaultFirmwareDigits };
        bool midiToOpen = false;
    };

    struct LogBridge
    {
        std::atomic<bool> alive { true };
        std::function<void(const juce::String&)> sink;
    };

    void handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage& message) override;

    void rememberNewDevices(const juce::Array<juce::MidiDeviceInfo>& devices,
                            juce::StringArray& knownIds,
                            juce::StringArray& enabledIds);
    static void fillFiltered(const juce::Array<juce::MidiDeviceInfo>& devices,
                             const juce::StringArray& enabledIds,
                             juce::Array<juce::MidiDeviceInfo>& filtered);

    void openInputFromSelection(int fromFilteredIndex, const juce::String& previousFromId);
    void openOutputFromSelection(int toFilteredIndex, const juce::String& previousToId);
    static const juce::MidiDeviceInfo* findDeviceToOpen(
        int filteredIndex,
        const juce::String& previousId,
        const juce::Array<juce::MidiDeviceInfo>& filtered,
        const juce::Array<juce::MidiDeviceInfo>& all);
    static void rememberOpenChoice(juce::String& savedId,
                                   const juce::String& previousId,
                                   const juce::MidiDeviceInfo* device);
    void startInput(const juce::MidiDeviceInfo& device);
    void startOutput(const juce::MidiDeviceInfo& device);

    ReplyState copyReplyState() const;
    void dispatchPlan(SynthProfile::SysexPlan plan,
                      const juce::MemoryBlock& framed,
                      const ReplyState& state);
    void sendInquiryReply(const ReplyState& state);
    void sendMasterDump();
    void logNow(const juce::String& line) const;
    void logAsync(const juce::String& line) const;
    void logInquiryReply(const ReplyState& state) const;

    std::shared_ptr<LogBridge> logBridge_;

    juce::Array<juce::MidiDeviceInfo> allInputs_;
    juce::Array<juce::MidiDeviceInfo> allOutputs_;
    juce::Array<juce::MidiDeviceInfo> filteredInputs_;
    juce::Array<juce::MidiDeviceInfo> filteredOutputs_;
    juce::StringArray enabledInputIds_;
    juce::StringArray enabledOutputIds_;
    juce::StringArray knownInputIds_;
    juce::StringArray knownOutputIds_;
    juce::String savedMidiToId_;
    juce::String savedMidiFromId_;
    bool hasPortFilter_ = false;
    std::unique_ptr<juce::MidiInput> midiInput_;

    mutable juce::CriticalSection stateLock_;
    SynthProfile::DeviceProfile profile_ { SynthProfile::DeviceProfile::kMatrix1000 };
    juce::String firmwareVersion_ { DeviceInquiry::kDefaultFirmwareDigits };
    std::unique_ptr<juce::MidiOutput> midiOutput_;
};
