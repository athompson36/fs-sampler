#pragma once

#include <cstdint>

#include "padsmith/edit/DerivedSampleEditor.h"

namespace padsmith::edit
{
struct PreviewPlaybackPlan
{
    // Source sample region to read from the underlying sample (end is exclusive).
    int64_t sourceReadStartSample{0};
    int64_t sourceReadEndSampleExclusive{0};

    // Number of output frames that preview playback should emit.
    int64_t outputFrameCount{0};

    // Fade sample counts to apply at preview time within the trimmed region.
    int64_t fadeInSamples{0};
    int64_t fadeOutSamples{0};
};

// Computes deterministic preview playback boundaries and fades from a trim+fade request.
PreviewPlaybackPlan computePreviewPlaybackPlan(int64_t totalSamples, TrimFadeEditRequest request);
} // namespace padsmith::edit

