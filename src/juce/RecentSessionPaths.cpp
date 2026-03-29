#include "RecentSessionPaths.h"

#include <juce_core/juce_core.h>

namespace padsmith::gui
{
void RecentSessionPaths::add(juce::ApplicationProperties& props, const juce::File& sessionJsonFile)
{
    if (!sessionJsonFile.existsAsFile())
    {
        return;
    }

    auto* settings = props.getUserSettings();
    if (settings == nullptr)
    {
        return;
    }

    const juce::String path = sessionJsonFile.getFullPathName();
    juce::StringArray items;
    items.addTokens(settings->getValue(kStorageKey), "\n", "");

    items.removeString(path, false);
    items.insert(0, path);
    while (items.size() > kMaxEntries)
    {
        items.remove(items.size() - 1);
    }

    settings->setValue(kStorageKey, items.joinIntoString("\n"));
}

juce::StringArray RecentSessionPaths::list(juce::ApplicationProperties& props)
{
    auto* settings = props.getUserSettings();
    if (settings == nullptr)
    {
        return {};
    }

    juce::StringArray items;
    items.addTokens(settings->getValue(kStorageKey), "\n", "");

    bool changed = false;
    for (int i = items.size(); --i >= 0;)
    {
        if (!juce::File{items[i]}.existsAsFile())
        {
            items.remove(i);
            changed = true;
        }
    }

    if (changed)
    {
        settings->setValue(kStorageKey, items.joinIntoString("\n"));
    }

    return items;
}

void RecentSessionPaths::clear(juce::ApplicationProperties& props)
{
    if (auto* settings = props.getUserSettings())
    {
        settings->setValue(kStorageKey, {});
    }
}
} // namespace padsmith::gui
