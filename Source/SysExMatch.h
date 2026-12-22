#pragma once

#include <juce_core/juce_core.h>

/** Exact SysEx frame match used by Device Inquiry and Master request checks. */
namespace SysExMatch
{
    inline bool equals(const juce::MemoryBlock& sysEx,
                       const juce::uint8* expected,
                       size_t length) noexcept
    {
        if (sysEx.getSize() != length)
            return false;

        const auto* data = static_cast<const juce::uint8*>(sysEx.getData());
        for (size_t i = 0; i < length; ++i)
        {
            if (data[i] != expected[i])
                return false;
        }
        return true;
    }
}
