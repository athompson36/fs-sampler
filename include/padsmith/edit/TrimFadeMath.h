#pragma once

#include <cstdint>
#include <utility>

namespace padsmith::edit
{
struct TrimRegion
{
    int64_t startSample{0};
    int64_t endSample{0}; // exclusive
};

// Computes a valid trim region within [0, totalSamples].
// - startSample is clamped into [0, totalSamples]
// - endSample is clamped into [0, totalSamples]
// - if endSample <= startSample, it is adjusted to produce a non-empty region when possible.
TrimRegion sanitizeTrimRegion(TrimRegion requested, int64_t totalSamples);

bool isValidTrimRegion(const TrimRegion& region, int64_t totalSamples);

int64_t trimLengthSamples(const TrimRegion& region);

struct FadeCounts
{
    int64_t fadeInSamples{0};
    int64_t fadeOutSamples{0};
};

// Clamps fade-in/out to fit within the region.
// Guarantees: fadeInSamples >= 0, fadeOutSamples >= 0, and (fadeInSamples + fadeOutSamples) <= regionLengthSamples.
FadeCounts computeFadeCounts(int64_t regionLengthSamples, int64_t requestedFadeInSamples, int64_t requestedFadeOutSamples);
} // namespace padsmith::edit

