#include <juce_core/juce_core.h>

#include "MidiPortIdentity.h"

class MidiPortIdentityTests : public juce::UnitTest
{
public:
    MidiPortIdentityTests() : juce::UnitTest("MidiPortIdentity") {}

    void runTest() override
    {
        testEndpointTokenKeepsLastSegment();
        testEndpointTokenWithoutSpace();
        testSameEndpointExactMatch();
        testSameEndpointAfterPrefixChange();
        testSameEndpointRejectsEmpty();
        testIndexOfIdentifierPrefersExactMatch();
        testIndexOfIdentifierFallsBackToEndpoint();
        testIndexOfIdentifierMissing();
    }

private:
    void testEndpointTokenKeepsLastSegment()
    {
        beginTest("endpointToken - last space-separated segment");

        expectEquals(MidiPortIdentity::endpointToken("deviceUID endpointUID"),
                     juce::String("endpointUID"));
    }

    void testEndpointTokenWithoutSpace()
    {
        beginTest("endpointToken - whole id when no space");

        expectEquals(MidiPortIdentity::endpointToken("  soloId  "), juce::String("soloId"));
    }

    void testSameEndpointExactMatch()
    {
        beginTest("sameEndpoint - exact identifier match");

        expect(MidiPortIdentity::sameEndpoint("dev ep", "dev ep"));
    }

    void testSameEndpointAfterPrefixChange()
    {
        beginTest("sameEndpoint - IAC reconnect may change deviceUID prefix");

        expect(MidiPortIdentity::sameEndpoint("oldUID endpointUID", "newUID endpointUID"));
    }

    void testSameEndpointRejectsEmpty()
    {
        beginTest("sameEndpoint - empty identifiers do not match");

        expect(! MidiPortIdentity::sameEndpoint({}, "endpointUID"));
        expect(! MidiPortIdentity::sameEndpoint("endpointUID", {}));
    }

    void testIndexOfIdentifierPrefersExactMatch()
    {
        beginTest("indexOfIdentifier - exact match before endpoint fallback");

        juce::StringArray ids;
        ids.add("aaa shared");
        ids.add("bbb shared");

        expectEquals(MidiPortIdentity::indexOfIdentifier(ids, "bbb shared"), 1);
    }

    void testIndexOfIdentifierFallsBackToEndpoint()
    {
        beginTest("indexOfIdentifier - endpoint token after CoreMIDI prefix change");

        juce::StringArray ids;
        ids.add("other ep1");
        ids.add("newUID ep2");

        expectEquals(MidiPortIdentity::indexOfIdentifier(ids, "oldUID ep2"), 1);
    }

    void testIndexOfIdentifierMissing()
    {
        beginTest("indexOfIdentifier - missing identifier");

        juce::StringArray ids;
        ids.add("dev ep1");

        expectEquals(MidiPortIdentity::indexOfIdentifier(ids, "dev ep9"),
                     MidiPortIdentity::kNoDeviceIndex);
    }
};

static MidiPortIdentityTests midiPortIdentityTests;
