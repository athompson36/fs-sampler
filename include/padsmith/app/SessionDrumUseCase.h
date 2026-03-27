#pragma once

#include <functional>
#include <string>
#include <vector>

#include "padsmith/app/DrumKitBuilder.h"
#include "padsmith/models/SessionModels.h"

namespace padsmith::app
{
struct SessionDrumApplyResult
{
    size_t kitIndex{0};
    int assignedPadCount{0};
    int addedDerivedSampleCount{0};
};

class SessionDrumUseCase
{
public:
    explicit SessionDrumUseCase(
        models::Session& session,
        std::function<void()> beforeSessionMutate = {});

    SessionDrumApplyResult applyDrumBuild(
        const DrumKitPipelineBuildResult& build,
        const std::string& kitId,
        const std::string& kitName);

private:
    models::Session& session_;
    std::function<void()> beforeSessionMutate_;
};
} // namespace padsmith::app
