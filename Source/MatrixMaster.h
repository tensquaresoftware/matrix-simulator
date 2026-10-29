#pragma once

#include <juce_core/juce_core.h>

/** Local Oberheim Matrix Master request / discovery-dump helpers.
    Constants mirrored from Matrix-Control discovery filter (reference only; not linked). */
namespace MatrixMaster
{
    constexpr juce::uint8 kSysExStart = 0xF0;
    constexpr juce::uint8 kSysExEnd = 0xF7;

    constexpr juce::uint8 kManufacturer = 0x10;
    constexpr juce::uint8 kDeviceFamily = 0x06;
    constexpr juce::uint8 kOpcodeMasterRequest = 0x04;
    constexpr juce::uint8 kOpcodeMasterDump = 0x03;

    /** Master-parameters request used by Matrix-Control discovery fallback. */
    constexpr juce::uint8 kMasterRequestMessage[] = {
        0xF0, 0x10, 0x06, 0x04, 0x03, 0x00, 0xF7
    };
    constexpr size_t kMasterRequestMessageLength = 7;

    /** Wire length accepted by Control discovery filter (478 preferred; 479 also accepted there). */
    constexpr size_t kDiscoveryDumpWireLength = 478;

    inline bool isMasterParametersRequest(const juce::MemoryBlock& sysEx) noexcept
    {
        if (sysEx.getSize() != kMasterRequestMessageLength)
            return false;

        const auto* data = static_cast<const juce::uint8*>(sysEx.getData());
        for (size_t i = 0; i < kMasterRequestMessageLength; ++i)
        {
            if (data[i] != kMasterRequestMessage[i])
                return false;
        }
        return true;
    }

    /** Zero-filled discovery stub: F0 10 06 03 ... F7, length 478.
        Control does not decode Master payload for discovery identity. */
    inline juce::MemoryBlock encodeDiscoveryDump()
    {
        juce::MemoryBlock dump;
        dump.setSize(kDiscoveryDumpWireLength, true);

        auto* data = static_cast<juce::uint8*>(dump.getData());
        data[0] = kSysExStart;
        data[1] = kManufacturer;
        data[2] = kDeviceFamily;
        data[3] = kOpcodeMasterDump;
        data[kDiscoveryDumpWireLength - 1] = kSysExEnd;

        return dump;
    }
}
