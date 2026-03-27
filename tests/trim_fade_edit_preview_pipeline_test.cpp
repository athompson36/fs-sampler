#include <cstdint>

#include "padsmith/edit/TrimFadeEditPreviewPipeline.h"

int main()
{
    using namespace padsmith::edit;

    const int64_t total = 100;

    TrimFadeEditRequest req1{
        .requestedTrim = TrimRegion{.startSample = -5, .endSample = 10},
        .requestedFadeInSamples = 80,
        .requestedFadeOutSamples = 50,
    };

    const auto result1 = computeTrimFadeEditPreviewPipeline(total, req1);
    if (result1.sanitizedTrim.startSample != result1.previewPlan.sourceReadStartSample)
    {
        return 1;
    }
    if (result1.sanitizedTrim.endSample != result1.previewPlan.sourceReadEndSampleExclusive)
    {
        return 1;
    }
    if (result1.previewPlan.outputFrameCount != (result1.sanitizedTrim.endSample - result1.sanitizedTrim.startSample))
    {
        return 1;
    }
    if (result1.fades.fadeInSamples != result1.previewPlan.fadeInSamples)
    {
        return 1;
    }
    if (result1.fades.fadeOutSamples != result1.previewPlan.fadeOutSamples)
    {
        return 1;
    }

    TrimFadeEditRequest req2{
        .requestedTrim = TrimRegion{.startSample = 50, .endSample = 40},
        .requestedFadeInSamples = 1,
        .requestedFadeOutSamples = 1,
    };
    const auto result2 = computeTrimFadeEditPreviewPipeline(total, req2);
    if (result2.sanitizedTrim.endSample != result2.sanitizedTrim.startSample + 1)
    {
        return 1;
    }
    if (result2.previewPlan.outputFrameCount != 1)
    {
        return 1;
    }
    if (result2.fades.fadeInSamples + result2.fades.fadeOutSamples != 1)
    {
        return 1;
    }

    const auto result3 = computeTrimFadeEditPreviewPipeline(/*totalSamples=*/0, req1);
    if (result3.previewPlan.outputFrameCount != 0 || result3.fades.fadeInSamples != 0 || result3.fades.fadeOutSamples != 0)
    {
        return 1;
    }
    return 0;
}

