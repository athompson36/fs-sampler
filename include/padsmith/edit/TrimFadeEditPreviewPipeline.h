#pragma once

#include "padsmith/edit/DerivedSampleEditor.h"
#include "padsmith/edit/PreviewPlaybackPlan.h"

namespace padsmith::edit
{
struct TrimFadeEditPreviewPipelineResult
{
    // Sanitized trim region and clamped fades used for metadata updates.
    TrimRegion sanitizedTrim;
    FadeCounts fades;

    // Deterministic preview playback boundaries and frame count.
    PreviewPlaybackPlan previewPlan;
};

// Computes a consistent preview+edit plan from the same inputs:
// - sanitizes trim region
// - clamps fades to fit the sanitized region
// - converts into deterministic preview playback boundaries
TrimFadeEditPreviewPipelineResult computeTrimFadeEditPreviewPipeline(int64_t totalSamples, TrimFadeEditRequest request);
} // namespace padsmith::edit

