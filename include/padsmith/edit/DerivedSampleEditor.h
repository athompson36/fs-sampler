#pragma once

#include <cstdint>

#include "padsmith/edit/TrimFadeMath.h"
#include "padsmith/models/SessionModels.h"

namespace padsmith::edit
{
struct TrimFadeEditRequest
{
    TrimRegion requestedTrim;
    int64_t requestedFadeInSamples{0};
    int64_t requestedFadeOutSamples{0};
};

struct TrimFadeEditResult
{
    TrimRegion sanitizedTrim;
    FadeCounts fades;
};

// Computes a safe, non-empty trim region and fade counts for a derived sample.
TrimFadeEditResult computeTrimFadeEdit(
    int64_t totalSamples,
    TrimFadeEditRequest request);

// Applies the computed trim/fade outcome to a DerivedSample (non-destructive: updates metadata only).
void applyTrimFadeToDerivedSample(
    models::DerivedSample& sample,
    int64_t totalSamples,
    TrimFadeEditRequest request);
} // namespace padsmith::edit

