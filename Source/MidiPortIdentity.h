#pragma once

#include <juce_core/juce_core.h>

/** CoreMIDI port identity helpers. JUCE ids are often "deviceUID endpointUID". */
namespace MidiPortIdentity
{
    inline constexpr int kNoDeviceIndex = -1;

    inline juce::String endpointToken(const juce::String& identifier)
    {
        const auto trimmed = identifier.trim();
        const int space = trimmed.lastIndexOfChar(' ');
        return space >= 0 ? trimmed.substring(space + 1).trim() : trimmed;
    }

    inline bool sameEndpoint(const juce::String& left, const juce::String& right)
    {
        if (left.isEmpty() || right.isEmpty())
            return false;
        if (left == right)
            return true;

        const auto a = endpointToken(left);
        const auto b = endpointToken(right);
        return a.isNotEmpty() && a == b;
    }

    inline int indexOfIdentifier(const juce::StringArray& identifiers,
                                 const juce::String& identifier)
    {
        for (int i = 0; i < identifiers.size(); ++i)
            if (identifiers[i] == identifier)
                return i;

        for (int i = 0; i < identifiers.size(); ++i)
            if (sameEndpoint(identifiers[i], identifier))
                return i;

        return kNoDeviceIndex;
    }
}
