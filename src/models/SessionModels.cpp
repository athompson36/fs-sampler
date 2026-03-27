#include "padsmith/models/SessionModels.h"

#include <array>

namespace padsmith::models
{
namespace
{
constexpr int kPadCount = 16;
}

Kit makeDefaultKit(const std::string& id, const std::string& name)
{
    Kit kit;
    kit.id = id;
    kit.name = name;
    kit.pads.reserve(kPadCount);
    for (int i = 0; i < kPadCount; ++i)
    {
        kit.pads.push_back(Pad{
            .index = i,
            .label = "Pad " + std::to_string(i + 1),
            .color = "default",
        });
    }
    return kit;
}

Session makeDefaultSession(const std::string& sessionId, const std::string& name, double sampleRate)
{
    Session session;
    session.sessionId = sessionId;
    session.name = name;
    session.sampleRate = sampleRate;
    return session;
}

bool isValidPadIndex(int index)
{
    return index >= 0 && index < kPadCount;
}

bool validateKitPads(const Kit& kit)
{
    if (kit.pads.size() != static_cast<size_t>(kPadCount))
    {
        return false;
    }

    std::array<bool, kPadCount> seen{};
    for (const auto& pad : kit.pads)
    {
        if (!isValidPadIndex(pad.index))
        {
            return false;
        }
        if (seen[pad.index])
        {
            return false;
        }
        seen[pad.index] = true;
    }

    for (const bool present : seen)
    {
        if (!present)
        {
            return false;
        }
    }
    return true;
}

bool tryReplacePadSample(Kit& kit, int padIndex, const std::string& sampleId)
{
    if (!isValidPadIndex(padIndex))
    {
        return false;
    }

    for (auto& pad : kit.pads)
    {
        if (pad.index == padIndex)
        {
            pad.sampleId = sampleId;
            return true;
        }
    }
    return false;
}
} // namespace padsmith::models
