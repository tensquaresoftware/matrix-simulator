#pragma once

#include <juce_core/juce_core.h>

#include "DeviceInquiry.h"
#include "MatrixMaster.h"

/** Synth Profile enum and SysEx response planning for Matrix-Simulator. */
namespace SynthProfile
{
    enum class DeviceProfile
    {
        kMatrix1000 = 0,
        kMatrix6Realistic = 1,
        kMatrix6Provisional = 2,
        kUnknownDevice = 3
    };

    /** Planned action for an inbound SysEx frame (pure; no I/O). */
    enum class SysexPlan
    {
        kIgnoreInquiry,
        kSendInquiryReply,
        kInquiryMidiToClosed,
        kSendMasterDump,
        kMasterMidiToClosed,
        kIgnoreOther
    };

    constexpr int kComboMatrix1000 = 1;
    constexpr int kComboMatrix6Realistic = 2;
    constexpr int kComboMatrix6Provisional = 3;
    constexpr int kComboUnknownDevice = 4;
    constexpr int kLegacyComboMatrix6Provisional = 2;
    constexpr int kLegacyComboUnknownDevice = 3;

    /** Combo IDs: 1=M-1000, 2=6/6R realistic, 3=6/6R provisional, 4=Unknown. */
    inline DeviceProfile profileFromComboId(int comboId) noexcept
    {
        switch (comboId)
        {
            case kComboMatrix6Realistic:
                return DeviceProfile::kMatrix6Realistic;
            case kComboMatrix6Provisional:
                return DeviceProfile::kMatrix6Provisional;
            case kComboUnknownDevice:
                return DeviceProfile::kUnknownDevice;
            default:
                return DeviceProfile::kMatrix1000;
        }
    }

    inline int comboIdFromProfile(DeviceProfile profile) noexcept
    {
        switch (profile)
        {
            case DeviceProfile::kMatrix6Realistic:
                return kComboMatrix6Realistic;
            case DeviceProfile::kMatrix6Provisional:
                return kComboMatrix6Provisional;
            case DeviceProfile::kUnknownDevice:
                return kComboUnknownDevice;
            case DeviceProfile::kMatrix1000:
                return kComboMatrix1000;
        }
        return kComboMatrix1000;
    }

    /** Prefs before synthProfileIdsV2: 1=M-1000, 2=provisional, 3=Unknown. */
    inline int migrateLegacyProfileComboId(int storedId) noexcept
    {
        if (storedId == kLegacyComboMatrix6Provisional)
            return kComboMatrix6Provisional;
        if (storedId == kLegacyComboUnknownDevice)
            return kComboUnknownDevice;
        return storedId;
    }

    inline juce::String profileLabel(DeviceProfile profile)
    {
        switch (profile)
        {
            case DeviceProfile::kMatrix1000:
                return "Matrix-1000";
            case DeviceProfile::kMatrix6Realistic:
                return "Matrix-6/6R (realistic)";
            case DeviceProfile::kMatrix6Provisional:
                return "Matrix-6/6R (provisional inquiry)";
            case DeviceProfile::kUnknownDevice:
                return "Unknown Device";
        }
        return "Invalid profile";
    }

    inline bool profileAnswersInquiry(DeviceProfile profile) noexcept
    {
        return profile != DeviceProfile::kMatrix6Realistic;
    }

    inline bool profileAnswersMasterDump(DeviceProfile profile) noexcept
    {
        return profile == DeviceProfile::kMatrix6Realistic;
    }

    inline juce::uint8 profileMemberLow(DeviceProfile profile) noexcept
    {
        switch (profile)
        {
            case DeviceProfile::kMatrix6Provisional:
            case DeviceProfile::kMatrix6Realistic:
                return DeviceInquiry::kMatrix6MemberLow;
            case DeviceProfile::kUnknownDevice:
                return DeviceInquiry::kUnknownMemberLow;
            case DeviceProfile::kMatrix1000:
                return DeviceInquiry::kExpectedMemberLow;
        }
        return DeviceInquiry::kExpectedMemberLow;
    }

    inline juce::uint8 profileMemberHigh(DeviceProfile profile) noexcept
    {
        switch (profile)
        {
            case DeviceProfile::kMatrix6Provisional:
            case DeviceProfile::kMatrix6Realistic:
                return DeviceInquiry::kMatrix6MemberHigh;
            case DeviceProfile::kUnknownDevice:
                return DeviceInquiry::kUnknownMemberHigh;
            case DeviceProfile::kMatrix1000:
                return DeviceInquiry::kExpectedMemberHigh;
        }
        return DeviceInquiry::kExpectedMemberHigh;
    }

    inline SysexPlan planSysexResponse(DeviceProfile profile,
                                       const juce::MemoryBlock& framed,
                                       bool midiToOpen) noexcept
    {
        if (DeviceInquiry::isDeviceInquiryRequest(framed))
        {
            if (! profileAnswersInquiry(profile))
                return SysexPlan::kIgnoreInquiry;

            return midiToOpen ? SysexPlan::kSendInquiryReply
                              : SysexPlan::kInquiryMidiToClosed;
        }

        if (MatrixMaster::isMasterParametersRequest(framed))
        {
            if (! profileAnswersMasterDump(profile))
                return SysexPlan::kIgnoreOther;

            return midiToOpen ? SysexPlan::kSendMasterDump
                              : SysexPlan::kMasterMidiToClosed;
        }

        return SysexPlan::kIgnoreOther;
    }
}
