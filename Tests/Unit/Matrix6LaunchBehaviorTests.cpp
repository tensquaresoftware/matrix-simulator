#include <juce_core/juce_core.h>

#include "DeviceInquiry.h"
#include "MatrixMaster.h"
#include "SynthProfile.h"

namespace
{
juce::MemoryBlock inquiryRequest()
{
    return juce::MemoryBlock(DeviceInquiry::kRequestMessage,
                             DeviceInquiry::kRequestMessageLength);
}

juce::MemoryBlock masterRequest()
{
    return juce::MemoryBlock(MatrixMaster::kMasterRequestMessage,
                             MatrixMaster::kMasterRequestMessageLength);
}

juce::MemoryBlock otherSysEx()
{
    const juce::uint8 bytes[] = { 0xF0, 0x10, 0x06, 0x0B, 0x00, 0xF7 };
    return juce::MemoryBlock(bytes, sizeof(bytes));
}
} // namespace

class Matrix6LaunchBehaviorTests : public juce::UnitTest
{
public:
    Matrix6LaunchBehaviorTests() : juce::UnitTest("Matrix6LaunchBehavior") {}

    void runTest() override
    {
        testMatrix1000Inquiry();
        testUnknownInquiry();
        testRealisticInquiryIgnored();
        testRealisticMasterDump();
        testProvisionalInquiry();
        testProvisionalAndOthersIgnoreMaster();
        testNonMatchingSysEx();
        testMidiToClosedPaths();
        testDiscoveryDumpShape();
        testProfileComboMigration();
    }

private:
    void testMatrix1000Inquiry()
    {
        beginTest("M-1000 Inquiry - send Identity Reply member 02 00");

        expectEquals(
            static_cast<int>(SynthProfile::planSysexResponse(
                SynthProfile::DeviceProfile::kMatrix1000, inquiryRequest(), true)),
            static_cast<int>(SynthProfile::SysexPlan::kSendInquiryReply));

        const auto reply = DeviceInquiry::encodeReply(
            SynthProfile::profileMemberLow(SynthProfile::DeviceProfile::kMatrix1000),
            SynthProfile::profileMemberHigh(SynthProfile::DeviceProfile::kMatrix1000),
            DeviceInquiry::kDefaultFirmwareDigits);
        const auto* data = static_cast<const juce::uint8*>(reply.getData());
        expectEquals(static_cast<int>(data[8]), static_cast<int>(DeviceInquiry::kExpectedMemberLow));
        expectEquals(static_cast<int>(data[9]), static_cast<int>(DeviceInquiry::kExpectedMemberHigh));
    }

    void testUnknownInquiry()
    {
        beginTest("Unknown Inquiry - send Identity Reply member 00 00");

        expectEquals(
            static_cast<int>(SynthProfile::planSysexResponse(
                SynthProfile::DeviceProfile::kUnknownDevice, inquiryRequest(), true)),
            static_cast<int>(SynthProfile::SysexPlan::kSendInquiryReply));

        const auto reply = DeviceInquiry::encodeReply(
            SynthProfile::profileMemberLow(SynthProfile::DeviceProfile::kUnknownDevice),
            SynthProfile::profileMemberHigh(SynthProfile::DeviceProfile::kUnknownDevice),
            DeviceInquiry::kDefaultFirmwareDigits);
        const auto* data = static_cast<const juce::uint8*>(reply.getData());
        expectEquals(static_cast<int>(data[8]), static_cast<int>(DeviceInquiry::kUnknownMemberLow));
        expectEquals(static_cast<int>(data[9]), static_cast<int>(DeviceInquiry::kUnknownMemberHigh));
    }

    void testRealisticInquiryIgnored()
    {
        beginTest("Realistic 6/6R Inquiry - ignore (no Identity Reply)");

        expectEquals(
            static_cast<int>(SynthProfile::planSysexResponse(
                SynthProfile::DeviceProfile::kMatrix6Realistic, inquiryRequest(), true)),
            static_cast<int>(SynthProfile::SysexPlan::kIgnoreInquiry));
        expectEquals(
            static_cast<int>(SynthProfile::planSysexResponse(
                SynthProfile::DeviceProfile::kMatrix6Realistic, inquiryRequest(), false)),
            static_cast<int>(SynthProfile::SysexPlan::kIgnoreInquiry));
    }

    void testRealisticMasterDump()
    {
        beginTest("Realistic 6/6R Master - send 478-byte discovery dump");

        expectEquals(
            static_cast<int>(SynthProfile::planSysexResponse(
                SynthProfile::DeviceProfile::kMatrix6Realistic, masterRequest(), true)),
            static_cast<int>(SynthProfile::SysexPlan::kSendMasterDump));

        const auto dump = MatrixMaster::encodeDiscoveryDump();
        expectEquals(static_cast<int>(dump.getSize()),
                     static_cast<int>(MatrixMaster::kDiscoveryDumpWireLength));
    }

    void testProvisionalInquiry()
    {
        beginTest("Provisional 6 Inquiry - send Identity Reply member 01 00");

        expectEquals(
            static_cast<int>(SynthProfile::planSysexResponse(
                SynthProfile::DeviceProfile::kMatrix6Provisional, inquiryRequest(), true)),
            static_cast<int>(SynthProfile::SysexPlan::kSendInquiryReply));

        const auto reply = DeviceInquiry::encodeReply(
            SynthProfile::profileMemberLow(SynthProfile::DeviceProfile::kMatrix6Provisional),
            SynthProfile::profileMemberHigh(SynthProfile::DeviceProfile::kMatrix6Provisional),
            DeviceInquiry::kDefaultFirmwareDigits);
        const auto* data = static_cast<const juce::uint8*>(reply.getData());
        expectEquals(static_cast<int>(data[8]), static_cast<int>(DeviceInquiry::kMatrix6MemberLow));
        expectEquals(static_cast<int>(data[9]), static_cast<int>(DeviceInquiry::kMatrix6MemberHigh));
    }

    void testProvisionalAndOthersIgnoreMaster()
    {
        beginTest("Provisional / M-1000 / Unknown - Master request ignored");

        expectEquals(
            static_cast<int>(SynthProfile::planSysexResponse(
                SynthProfile::DeviceProfile::kMatrix6Provisional, masterRequest(), true)),
            static_cast<int>(SynthProfile::SysexPlan::kIgnoreOther));
        expectEquals(
            static_cast<int>(SynthProfile::planSysexResponse(
                SynthProfile::DeviceProfile::kMatrix1000, masterRequest(), true)),
            static_cast<int>(SynthProfile::SysexPlan::kIgnoreOther));
        expectEquals(
            static_cast<int>(SynthProfile::planSysexResponse(
                SynthProfile::DeviceProfile::kUnknownDevice, masterRequest(), true)),
            static_cast<int>(SynthProfile::SysexPlan::kIgnoreOther));
    }

    void testNonMatchingSysEx()
    {
        beginTest("Non-matching SysEx - ignore for any profile");

        for (auto profile : {
                 SynthProfile::DeviceProfile::kMatrix1000,
                 SynthProfile::DeviceProfile::kMatrix6Realistic,
                 SynthProfile::DeviceProfile::kMatrix6Provisional,
                 SynthProfile::DeviceProfile::kUnknownDevice })
        {
            expectEquals(
                static_cast<int>(SynthProfile::planSysexResponse(profile, otherSysEx(), true)),
                static_cast<int>(SynthProfile::SysexPlan::kIgnoreOther));
        }
    }

    void testMidiToClosedPaths()
    {
        beginTest("MIDI To closed - Inquiry/Master plans report closed when applicable");

        expectEquals(
            static_cast<int>(SynthProfile::planSysexResponse(
                SynthProfile::DeviceProfile::kMatrix1000, inquiryRequest(), false)),
            static_cast<int>(SynthProfile::SysexPlan::kInquiryMidiToClosed));
        expectEquals(
            static_cast<int>(SynthProfile::planSysexResponse(
                SynthProfile::DeviceProfile::kMatrix6Realistic, masterRequest(), false)),
            static_cast<int>(SynthProfile::SysexPlan::kMasterMidiToClosed));
    }

    void testDiscoveryDumpShape()
    {
        beginTest("Discovery dump - F0 10 06 03 ... F7 length 478");

        const auto dump = MatrixMaster::encodeDiscoveryDump();
        expect(MatrixMaster::isMasterParametersRequest(
            juce::MemoryBlock(MatrixMaster::kMasterRequestMessage,
                              MatrixMaster::kMasterRequestMessageLength)));
        expectEquals(static_cast<int>(dump.getSize()),
                     static_cast<int>(MatrixMaster::kDiscoveryDumpWireLength));
        const auto* data = static_cast<const juce::uint8*>(dump.getData());
        expectEquals(static_cast<int>(data[0]), static_cast<int>(MatrixMaster::kSysExStart));
        expectEquals(static_cast<int>(data[1]), static_cast<int>(MatrixMaster::kManufacturer));
        expectEquals(static_cast<int>(data[2]), static_cast<int>(MatrixMaster::kDeviceFamily));
        expectEquals(static_cast<int>(data[3]), static_cast<int>(MatrixMaster::kOpcodeMasterDump));
        expectEquals(static_cast<int>(data[MatrixMaster::kDiscoveryDumpWireLength - 1]),
                     static_cast<int>(MatrixMaster::kSysExEnd));

        bool interiorZero = true;
        for (size_t i = 4; i < MatrixMaster::kDiscoveryDumpWireLength - 1; ++i)
        {
            if (data[i] != 0)
            {
                interiorZero = false;
                break;
            }
        }
        expect(interiorZero);
    }

    void testProfileComboMigration()
    {
        beginTest("Legacy prefs remap and combo id round-trip");

        expectEquals(SynthProfile::migrateLegacyProfileComboId(SynthProfile::kComboMatrix1000),
                     SynthProfile::kComboMatrix1000);
        expectEquals(SynthProfile::migrateLegacyProfileComboId(SynthProfile::kLegacyComboMatrix6Provisional),
                     SynthProfile::kComboMatrix6Provisional);
        expectEquals(SynthProfile::migrateLegacyProfileComboId(SynthProfile::kLegacyComboUnknownDevice),
                     SynthProfile::kComboUnknownDevice);
        expectEquals(SynthProfile::migrateLegacyProfileComboId(SynthProfile::kComboUnknownDevice),
                     SynthProfile::kComboUnknownDevice);

        using DP = SynthProfile::DeviceProfile;
        expectEquals(static_cast<int>(SynthProfile::profileFromComboId(SynthProfile::kComboMatrix1000)),
                     static_cast<int>(DP::kMatrix1000));
        expectEquals(static_cast<int>(SynthProfile::profileFromComboId(SynthProfile::kComboMatrix6Realistic)),
                     static_cast<int>(DP::kMatrix6Realistic));
        expectEquals(static_cast<int>(SynthProfile::profileFromComboId(SynthProfile::kComboMatrix6Provisional)),
                     static_cast<int>(DP::kMatrix6Provisional));
        expectEquals(static_cast<int>(SynthProfile::profileFromComboId(SynthProfile::kComboUnknownDevice)),
                     static_cast<int>(DP::kUnknownDevice));

        expectEquals(SynthProfile::comboIdFromProfile(DP::kMatrix1000), SynthProfile::kComboMatrix1000);
        expectEquals(SynthProfile::comboIdFromProfile(DP::kMatrix6Realistic),
                     SynthProfile::kComboMatrix6Realistic);
        expectEquals(SynthProfile::comboIdFromProfile(DP::kMatrix6Provisional),
                     SynthProfile::kComboMatrix6Provisional);
        expectEquals(SynthProfile::comboIdFromProfile(DP::kUnknownDevice),
                     SynthProfile::kComboUnknownDevice);

        for (int id = SynthProfile::kComboMatrix1000; id <= SynthProfile::kComboUnknownDevice; ++id)
            expectEquals(SynthProfile::comboIdFromProfile(SynthProfile::profileFromComboId(id)), id);
    }
};

static Matrix6LaunchBehaviorTests matrix6LaunchBehaviorTests;
