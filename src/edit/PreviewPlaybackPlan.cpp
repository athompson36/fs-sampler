#include "padsmith/edit/PreviewPlaybackPlan.h"

namespace padsmith::edit
{
PreviewPlaybackPlan computePreviewPlaybackPlan(int64_t totalSamples, TrimFadeEditRequest request)
{
    const auto sanitizedTrim = sanitizeTrimRegion(request.requestedTrim, totalSamples);
    const int64_t regionLen = trimLengthSamples(sanitizedTrim);
    const auto fades = computeFadeCounts(
        regionLen,
        request.requestedFadeInSamples,
        request.requestedFadeOutSamples);

    return PreviewPlaybackPlan{
        .sourceReadStartSample = sanitizedTrim.startSample,
        .sourceReadEndSampleExclusive = sanitizedTrim.endSample,
        .outputFrameCount = regionLen,
        .fadeInSamples = fades.fadeInSamples,
        .fadeOutSamples = fades.fadeOutSamples,
    };
}
} // namespace padsmith::edit

