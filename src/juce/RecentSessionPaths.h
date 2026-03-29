#pragma once

#include <juce_data_structures/juce_data_structures.h>

namespace padsmith::gui
{
// Persists last opened/saved session JSON paths in ApplicationProperties user settings.
struct RecentSessionPaths
{
    static constexpr int kMaxEntries = 10;
    static constexpr const char* kStorageKey = "recentSessionFiles";

    static void add(juce::ApplicationProperties& props, const juce::File& sessionJsonFile);
    static juce::StringArray list(juce::ApplicationProperties& props);
    static void clear(juce::ApplicationProperties& props);
};
} // namespace padsmith::gui
