#include "MidiSession.h"

#include <juce_events/juce_events.h>

#include "DeviceInquiry.h"
#include "MatrixMaster.h"
#include "MidiPortIdentity.h"

namespace
{
    juce::String hexByte(juce::uint8 value)
    {
        return juce::String::toHexString(static_cast<int>(value)).paddedLeft('0', 2);
    }
}

MidiSession::MidiSession()
    : logBridge_(std::make_shared<LogBridge>())
{
}

MidiSession::~MidiSession()
{
    logBridge_->alive.store(false);
    closePorts();
}

void MidiSession::setLogSink(std::function<void(const juce::String&)> logSink)
{
    logBridge_->sink = std::move(logSink);
}

void MidiSession::setProfile(SynthProfile::DeviceProfile profile)
{
    const juce::ScopedLock lock(stateLock_);
    profile_ = profile;
}

void MidiSession::setFirmwareVersion(const juce::String& version)
{
    const juce::ScopedLock lock(stateLock_);
    firmwareVersion_ = version;
}

void MidiSession::setHasPortFilter(bool enabled)
{
    hasPortFilter_ = enabled;
}

void MidiSession::seedEnabledFromAvailableDevices()
{
    for (const auto& device : juce::MidiInput::getAvailableDevices())
        enabledInputIds_.addIfNotAlreadyThere(device.identifier);
    for (const auto& device : juce::MidiOutput::getAvailableDevices())
        enabledOutputIds_.addIfNotAlreadyThere(device.identifier);
}

void MidiSession::rememberAvailableDevices()
{
    for (const auto& device : juce::MidiInput::getAvailableDevices())
        knownInputIds_.addIfNotAlreadyThere(device.identifier);
    for (const auto& device : juce::MidiOutput::getAvailableDevices())
        knownOutputIds_.addIfNotAlreadyThere(device.identifier);
}

void MidiSession::refreshDeviceLists()
{
    allInputs_ = juce::MidiInput::getAvailableDevices();
    allOutputs_ = juce::MidiOutput::getAvailableDevices();
    rememberNewDevices(allInputs_, knownInputIds_, enabledInputIds_);
    rememberNewDevices(allOutputs_, knownOutputIds_, enabledOutputIds_);
    fillFiltered(allInputs_, enabledInputIds_, filteredInputs_);
    fillFiltered(allOutputs_, enabledOutputIds_, filteredOutputs_);
}

void MidiSession::swapSavedPortIds()
{
    std::swap(savedMidiFromId_, savedMidiToId_);
}

void MidiSession::openFromSelection(int fromFilteredIndex, int toFilteredIndex)
{
    closePorts();

    const auto previousFromId = savedMidiFromId_;
    const auto previousToId = savedMidiToId_;
    openInputFromSelection(fromFilteredIndex, previousFromId);
    openOutputFromSelection(toFilteredIndex, previousToId);
}

void MidiSession::closePorts()
{
    if (midiInput_ != nullptr)
    {
        midiInput_->stop();
        midiInput_.reset();
    }

    const juce::ScopedLock lock(stateLock_);
    midiOutput_.reset();
}

bool MidiSession::outputIsOpen() const
{
    const juce::ScopedLock lock(stateLock_);
    return midiOutput_ != nullptr;
}

bool MidiSession::bothPortsOpen() const
{
    return inputIsOpen() && outputIsOpen();
}

void MidiSession::handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage& message)
{
    if (! message.isSysEx())
        return;

    const juce::MemoryBlock framed(message.getRawData(),
                                   static_cast<size_t>(message.getRawDataSize()));
    const auto state = copyReplyState();
    dispatchPlan(SynthProfile::planSysexResponse(state.profile, framed, state.midiToOpen),
                 framed,
                 state);
}

void MidiSession::rememberNewDevices(const juce::Array<juce::MidiDeviceInfo>& devices,
                                     juce::StringArray& knownIds,
                                     juce::StringArray& enabledIds)
{
    for (const auto& device : devices)
    {
        if (knownIds.contains(device.identifier))
            continue;

        knownIds.add(device.identifier);
        if (! hasPortFilter_)
            enabledIds.addIfNotAlreadyThere(device.identifier);
    }
}

juce::StringArray MidiSession::identifiersOf(const juce::Array<juce::MidiDeviceInfo>& devices)
{
    juce::StringArray identifiers;
    for (const auto& device : devices)
        identifiers.add(device.identifier);
    return identifiers;
}

void MidiSession::fillFiltered(const juce::Array<juce::MidiDeviceInfo>& devices,
                               const juce::StringArray& enabledIds,
                               juce::Array<juce::MidiDeviceInfo>& filtered)
{
    filtered.clear();
    for (const auto& device : devices)
        if (enabledIds.contains(device.identifier))
            filtered.add(device);
}

void MidiSession::openInputFromSelection(int fromFilteredIndex, const juce::String& previousFromId)
{
    const auto* device = findDeviceToOpen(fromFilteredIndex,
                                          previousFromId,
                                          filteredInputs_,
                                          allInputs_);
    rememberOpenChoice(savedMidiFromId_, previousFromId, device);
    if (device != nullptr)
        startInput(*device);
}

void MidiSession::openOutputFromSelection(int toFilteredIndex, const juce::String& previousToId)
{
    const auto* device = findDeviceToOpen(toFilteredIndex,
                                          previousToId,
                                          filteredOutputs_,
                                          allOutputs_);
    rememberOpenChoice(savedMidiToId_, previousToId, device);
    if (device != nullptr)
        startOutput(*device);
}

const juce::MidiDeviceInfo* MidiSession::findDeviceToOpen(
    int filteredIndex,
    const juce::String& previousId,
    const juce::Array<juce::MidiDeviceInfo>& filtered,
    const juce::Array<juce::MidiDeviceInfo>& all)
{
    if (filteredIndex >= 0 && filteredIndex < filtered.size())
        return &filtered.getReference(filteredIndex);

    if (previousId.isEmpty())
        return nullptr;

    const int match = MidiPortIdentity::indexOfIdentifier(identifiersOf(all), previousId);
    if (match < 0)
        return nullptr;

    return &all.getReference(match);
}

void MidiSession::rememberOpenChoice(juce::String& savedId,
                                     const juce::String& previousId,
                                     const juce::MidiDeviceInfo* device)
{
    if (device != nullptr)
    {
        savedId = device->identifier;
        return;
    }

    savedId = previousId;
}

void MidiSession::startInput(const juce::MidiDeviceInfo& device)
{
    midiInput_ = juce::MidiInput::openDevice(device.identifier, this);
    if (midiInput_ != nullptr)
    {
        midiInput_->start();
        logNow("Listening on MIDI From: " + device.name);
        return;
    }

    logNow("Failed to open MIDI From: " + device.name);
}

void MidiSession::startOutput(const juce::MidiDeviceInfo& device)
{
    auto output = juce::MidiOutput::openDevice(device.identifier);
    if (output != nullptr)
    {
        {
            const juce::ScopedLock lock(stateLock_);
            midiOutput_ = std::move(output);
        }
        logNow("Replying on MIDI To: " + device.name);
        return;
    }

    logNow("Failed to open MIDI To: " + device.name);
}

MidiSession::ReplyState MidiSession::copyReplyState() const
{
    const juce::ScopedLock lock(stateLock_);
    return { profile_, firmwareVersion_, midiOutput_ != nullptr };
}

void MidiSession::dispatchPlan(SynthProfile::SysexPlan plan,
                               const juce::MemoryBlock& framed,
                               const ReplyState& state)
{
    switch (plan)
    {
        case SynthProfile::SysexPlan::kIgnoreInquiry:
            logAsync("Inquiry ignored (realistic Matrix-6/6R)");
            return;
        case SynthProfile::SysexPlan::kInquiryMidiToClosed:
            logAsync("Inquiry received but MIDI To is not open");
            return;
        case SynthProfile::SysexPlan::kMasterMidiToClosed:
            logAsync("Master request received but MIDI To is not open");
            return;
        case SynthProfile::SysexPlan::kIgnoreOther:
            logAsync("Ignored non-inquiry SysEx (" + juce::String(static_cast<int>(framed.getSize()))
                     + " bytes)");
            return;
        case SynthProfile::SysexPlan::kSendInquiryReply:
            sendInquiryReply(state);
            return;
        case SynthProfile::SysexPlan::kSendMasterDump:
            sendMasterDump();
            return;
    }
}

void MidiSession::sendInquiryReply(const ReplyState& state)
{
    {
        const juce::ScopedLock lock(stateLock_);
        if (midiOutput_ == nullptr)
        {
            logAsync("Inquiry received but MIDI To is not open");
            return;
        }

        const auto reply = DeviceInquiry::encodeReply(
            SynthProfile::profileMemberLow(state.profile),
            SynthProfile::profileMemberHigh(state.profile),
            state.version);
        midiOutput_->sendMessageNow(juce::MidiMessage(reply.getData(),
                                                      static_cast<int>(reply.getSize())));
    }

    logInquiryReply(state);
}

void MidiSession::sendMasterDump()
{
    {
        const juce::ScopedLock lock(stateLock_);
        if (midiOutput_ == nullptr)
        {
            logAsync("Master request received but MIDI To is not open");
            return;
        }

        const auto dump = MatrixMaster::encodeDiscoveryDump();
        midiOutput_->sendMessageNow(juce::MidiMessage(dump.getData(),
                                                      static_cast<int>(dump.getSize())));
    }

    logAsync("Master request -> sent discovery Master dump ("
             + juce::String(static_cast<int>(MatrixMaster::kDiscoveryDumpWireLength))
             + " bytes)");
}

void MidiSession::logNow(const juce::String& line) const
{
    if (logBridge_ != nullptr && logBridge_->sink != nullptr)
        logBridge_->sink(line);
}

void MidiSession::logAsync(const juce::String& line) const
{
    const auto bridge = logBridge_;
    juce::MessageManager::callAsync([bridge, line]
    {
        if (bridge != nullptr && bridge->alive.load() && bridge->sink != nullptr)
            bridge->sink(line);
    });
}

void MidiSession::logInquiryReply(const ReplyState& state) const
{
    juce::uint8 rev[4];
    DeviceInquiry::packFirmwareVersionBytes(state.version, rev);
    const auto label = SynthProfile::profileLabel(state.profile);
    logAsync("Inquiry received -> replied as " + label
             + " (member "
             + hexByte(SynthProfile::profileMemberLow(state.profile)) + " "
             + hexByte(SynthProfile::profileMemberHigh(state.profile))
             + ", rev "
             + hexByte(rev[0]) + " " + hexByte(rev[1]) + " "
             + hexByte(rev[2]) + " " + hexByte(rev[3])
             + ")");
}
