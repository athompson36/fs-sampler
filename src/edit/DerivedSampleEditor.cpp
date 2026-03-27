#include "padsmith/edit/DerivedSampleEditor.h"

namespace padsmith::edit
{
TrimFadeEditResult computeTrimFadeEdit(int64_t totalSamples, TrimFadeEditRequest request)
{
    const TrimRegion sanitized = sanitizeTrimRegion(request.requestedTrim, totalSamples);
    const int64_t regionLen = trimLengthSamples(sanitized);
    const FadeCounts fades = computeFadeCounts(
        regionLen,
        request.requestedFadeInSamples,
        request.requestedFadeOutSamples);

    return TrimFadeEditResult{
        .sanitizedTrim = sanitized,
        .fades = fades,
    };
}

void applyTrimFadeToDerivedSample(
    models::DerivedSample& sample,
    int64_t totalSamples,
    TrimFadeEditRequest request)
{
    const auto result = computeTrimFadeEdit(totalSamples, request);
    sample.startSample = result.sanitizedTrim.startSample;
    sample.endSample = result.sanitizedTrim.endSample;
    sample.fadeInSamples = result.fades.fadeInSamples;
    sample.fadeOutSamples = result.fades.fadeOutSamples;
}
} // namespace padsmith::edit

