#include <cstdint>

#include "padsmith/edit/PreviewPlaybackPlan.h"

int main()
{
    using namespace padsmith::edit;

    const int64_t total = 100;

    TrimFadeEditRequest req1{
        .requestedTrim = TrimRegion{.startSample = -5, .endSample = 10},
        .requestedFadeInSamples = 80,
        .requestedFadeOutSamples = 50,
    };

    const auto plan1 = computePreviewPlaybackPlan(total, req1);
    if (plan1.sourceReadStartSample != 0 || plan1.sourceReadEndSampleExclusive != 10)
    {
        return 1;
    }
    if (plan1.outputFrameCount != 10)
    {
        return 1;
    }
    if (plan1.fadeInSamples != 0 || plan1.fadeOutSamples != 10)
    {
        return 1;
    }

    TrimFadeEditRequest req2{
        .requestedTrim = TrimRegion{.startSample = 20, .endSample = 70},
        .requestedFadeInSamples = 10,
        .requestedFadeOutSamples = 10,
    };
    const auto plan2 = computePreviewPlaybackPlan(total, req2);
    if (plan2.sourceReadStartSample != 20 || plan2.sourceReadEndSampleExclusive != 70)
    {
        return 1;
    }
    if (plan2.outputFrameCount != 50)
    {
        return 1;
    }
    if (plan2.fadeInSamples != 10 || plan2.fadeOutSamples != 10)
    {
        return 1;
    }

    TrimFadeEditRequest req3{
        .requestedTrim = TrimRegion{.startSample = 0, .endSample = 0},
        .requestedFadeInSamples = 10,
        .requestedFadeOutSamples = 10,
    };
    const auto plan3 = computePreviewPlaybackPlan(/*totalSamples=*/0, req3);
    if (plan3.outputFrameCount != 0 || plan3.fadeInSamples != 0 || plan3.fadeOutSamples != 0)
    {
        return 1;
    }

    return 0;
}

