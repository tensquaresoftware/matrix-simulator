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
            (int) SynthProfile::planSysexResponse(
                SynthProfile::DeviceProfile::kMatrix1000, inquiryRequest(), true),
            (int) SynthProfile::SysexPlan::kSendInquiryReply);

        const auto reply = DeviceInquiry::encodeReply(
            SynthProfile::profileMemberLow(SynthProfile::DeviceProfile::kMatrix1000),
            SynthProfile::profileMemberHigh(SynthProfile::DeviceProfile::kMatrix1000),
            "111");
        const auto* data = static_cast<const juce::uint8*>(reply.getData());
        expectEquals((int) data[8], (int) DeviceInquiry::kExpectedMemberLow);
        expectEquals((int) data[9], (int) DeviceInquiry::kExpectedMemberHigh);
    }

    void testUnknownInquiry()
    {
        beginTest("Unknown Inquiry - send Identity Reply member 00 00");

        expectEquals(
            (int) SynthProfile::planSysexResponse(
                SynthProfile::DeviceProfile::kUnknownDevice, inquiryRequest(), true),
            (int) SynthProfile::SysexPlan::kSendInquiryReply);

        const auto reply = DeviceInquiry::encodeReply(
            SynthProfile::profileMemberLow(SynthProfile::DeviceProfile::kUnknownDevice),
            SynthProfile::profileMemberHigh(SynthProfile::DeviceProfile::kUnknownDevice),
            "111");
        const auto* data = static_cast<const juce::uint8*>(reply.getData());
        expectEquals((int) data[8], (int) DeviceInquiry::kUnknownMemberLow);
        expectEquals((int) data[9], (int) DeviceInquiry::kUnknownMemberHigh);
    }

    void testRealisticInquiryIgnored()
    {
        beginTest("Realistic 6/6R Inquiry - ignore (no Identity Reply)");

        expectEquals(
            (int) SynthProfile::planSysexResponse(
                SynthProfile::DeviceProfile::kMatrix6Realistic, inquiryRequest(), true),
            (int) SynthProfile::SysexPlan::kIgnoreInquiry);
        expectEquals(
            (int) SynthProfile::planSysexResponse(
                SynthProfile::DeviceProfile::kMatrix6Realistic, inquiryRequest(), false),
            (int) SynthProfile::SysexPlan::kIgnoreInquiry);
    }

    void testRealisticMasterDump()
    {
        beginTest("Realistic 6/6R Master - send 478-byte discovery dump");

        expectEquals(
            (int) SynthProfile::planSysexResponse(
                SynthProfile::DeviceProfile::kMatrix6Realistic, masterRequest(), true),
            (int) SynthProfile::SysexPlan::kSendMasterDump);

        const auto dump = MatrixMaster::encodeDiscoveryDump();
        expectEquals((int) dump.getSize(),
                     (int) MatrixMaster::kDiscoveryDumpWireLength);
    }

    void testProvisionalInquiry()
    {
        beginTest("Provisional 6 Inquiry - send Identity Reply member 01 00");

        expectEquals(
            (int) SynthProfile::planSysexResponse(
                SynthProfile::DeviceProfile::kMatrix6Provisional, inquiryRequest(), true),
            (int) SynthProfile::SysexPlan::kSendInquiryReply);

        const auto reply = DeviceInquiry::encodeReply(
            SynthProfile::profileMemberLow(SynthProfile::DeviceProfile::kMatrix6Provisional),
            SynthProfile::profileMemberHigh(SynthProfile::DeviceProfile::kMatrix6Provisional),
            "111");
        const auto* data = static_cast<const juce::uint8*>(reply.getData());
        expectEquals((int) data[8], (int) DeviceInquiry::kMatrix6MemberLow);
        expectEquals((int) data[9], (int) DeviceInquiry::kMatrix6MemberHigh);
    }

    void testProvisionalAndOthersIgnoreMaster()
    {
        beginTest("Provisional / M-1000 / Unknown - Master request ignored");

        expectEquals(
            (int) SynthProfile::planSysexResponse(
                SynthProfile::DeviceProfile::kMatrix6Provisional, masterRequest(), true),
            (int) SynthProfile::SysexPlan::kIgnoreOther);
        expectEquals(
            (int) SynthProfile::planSysexResponse(
                SynthProfile::DeviceProfile::kMatrix1000, masterRequest(), true),
            (int) SynthProfile::SysexPlan::kIgnoreOther);
        expectEquals(
            (int) SynthProfile::planSysexResponse(
                SynthProfile::DeviceProfile::kUnknownDevice, masterRequest(), true),
            (int) SynthProfile::SysexPlan::kIgnoreOther);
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
                (int) SynthProfile::planSysexResponse(profile, otherSysEx(), true),
                (int) SynthProfile::SysexPlan::kIgnoreOther);
        }
    }

    void testMidiToClosedPaths()
    {
        beginTest("MIDI To closed - Inquiry/Master plans report closed when applicable");

        expectEquals(
            (int) SynthProfile::planSysexResponse(
                SynthProfile::DeviceProfile::kMatrix1000, inquiryRequest(), false),
            (int) SynthProfile::SysexPlan::kInquiryMidiToClosed);
        expectEquals(
            (int) SynthProfile::planSysexResponse(
                SynthProfile::DeviceProfile::kMatrix6Realistic, masterRequest(), false),
            (int) SynthProfile::SysexPlan::kMasterMidiToClosed);
    }

    void testDiscoveryDumpShape()
    {
        beginTest("Discovery dump - F0 10 06 03 ... F7 length 478");

        const auto dump = MatrixMaster::encodeDiscoveryDump();
        expect(MatrixMaster::isMasterParametersRequest(
            juce::MemoryBlock(MatrixMaster::kMasterRequestMessage,
                              MatrixMaster::kMasterRequestMessageLength)));
        expectEquals((int) dump.getSize(), 478);
        const auto* data = static_cast<const juce::uint8*>(dump.getData());
        expectEquals((int) data[0], 0xF0);
        expectEquals((int) data[1], 0x10);
        expectEquals((int) data[2], 0x06);
        expectEquals((int) data[3], 0x03);
        expectEquals((int) data[477], 0xF7);

        bool interiorZero = true;
        for (size_t i = 4; i <= 476; ++i)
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

        expectEquals(SynthProfile::migrateLegacyProfileComboId(1), 1);
        expectEquals(SynthProfile::migrateLegacyProfileComboId(2), 3);
        expectEquals(SynthProfile::migrateLegacyProfileComboId(3), 4);
        expectEquals(SynthProfile::migrateLegacyProfileComboId(4), 4);

        using DP = SynthProfile::DeviceProfile;
        expectEquals((int) SynthProfile::profileFromComboId(1), (int) DP::kMatrix1000);
        expectEquals((int) SynthProfile::profileFromComboId(2), (int) DP::kMatrix6Realistic);
        expectEquals((int) SynthProfile::profileFromComboId(3), (int) DP::kMatrix6Provisional);
        expectEquals((int) SynthProfile::profileFromComboId(4), (int) DP::kUnknownDevice);

        expectEquals(SynthProfile::comboIdFromProfile(DP::kMatrix1000), 1);
        expectEquals(SynthProfile::comboIdFromProfile(DP::kMatrix6Realistic), 2);
        expectEquals(SynthProfile::comboIdFromProfile(DP::kMatrix6Provisional), 3);
        expectEquals(SynthProfile::comboIdFromProfile(DP::kUnknownDevice), 4);

        for (int id = 1; id <= 4; ++id)
            expectEquals(SynthProfile::comboIdFromProfile(SynthProfile::profileFromComboId(id)), id);
    }
};

static Matrix6LaunchBehaviorTests matrix6LaunchBehaviorTests;
