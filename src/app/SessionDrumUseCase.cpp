#include "padsmith/app/SessionDrumUseCase.h"

#include <unordered_map>

namespace padsmith::app
{
SessionDrumUseCase::SessionDrumUseCase(models::Session& session, std::function<void()> beforeSessionMutate)
    : session_(session)
    , beforeSessionMutate_(std::move(beforeSessionMutate))
{
}

SessionDrumApplyResult SessionDrumUseCase::applyDrumBuild(
    const DrumKitPipelineBuildResult& build,
    const std::string& kitId,
    const std::string& kitName)
{
    if (beforeSessionMutate_)
    {
        beforeSessionMutate_();
    }

    SessionDrumApplyResult result;

    size_t kitIndex = session_.kits.size();
    for (size_t i = 0; i < session_.kits.size(); ++i)
    {
        if (session_.kits[i].id == kitId)
        {
            kitIndex = i;
            break;
        }
    }

    models::Kit kit = build.kit;
    kit.id = kitId;
    kit.name = kitName;

    // Rebase derived IDs to avoid collisions in session scope.
    std::unordered_map<std::string, std::string> idMap;
    int nextId = static_cast<int>(session_.derivedSamples.size()) + 1;
    std::vector<models::DerivedSample> rebased;
    rebased.reserve(build.derivedSamples.size());
    for (const auto& d : build.derivedSamples)
    {
        models::DerivedSample copy = d;
        const std::string oldId = copy.id;
        copy.id = "derived-" + std::to_string(nextId++);
        idMap[oldId] = copy.id;
        rebased.push_back(copy);
    }

    for (auto& pad : kit.pads)
    {
        const auto it = idMap.find(pad.sampleId);
        if (it != idMap.end())
        {
            pad.sampleId = it->second;
        }
    }

    if (kitIndex == session_.kits.size())
    {
        session_.kits.push_back(kit);
    }
    else
    {
        session_.kits[kitIndex] = kit;
    }

    session_.derivedSamples.insert(
        session_.derivedSamples.end(),
        rebased.begin(),
        rebased.end());

    result.kitIndex = kitIndex;
    result.assignedPadCount = static_cast<int>(build.assignments.size());
    result.addedDerivedSampleCount = static_cast<int>(rebased.size());
    return result;
}
} // namespace padsmith::app
