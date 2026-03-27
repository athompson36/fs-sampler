#include "padsmith/edit/TrimFadeEditPreviewPipeline.h"

namespace padsmith::edit
{
TrimFadeEditPreviewPipelineResult computeTrimFadeEditPreviewPipeline(int64_t totalSamples, TrimFadeEditRequest request)
{
    const auto editResult = computeTrimFadeEdit(totalSamples, request);
    const auto previewPlan = computePreviewPlaybackPlan(totalSamples, request);

    // Cross-check: we want the plan to align with sanitized trim + fades.
    TrimFadeEditPreviewPipelineResult result{
        .sanitizedTrim = editResult.sanitizedTrim,
        .fades = editResult.fades,
        .previewPlan = previewPlan,
    };
    return result;
}
} // namespace padsmith::edit

