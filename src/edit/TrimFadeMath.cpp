#include "padsmith/edit/TrimFadeMath.h"

#include <algorithm>

namespace padsmith::edit
{
namespace
{
int64_t clampI64(int64_t v, int64_t lo, int64_t hi)
{
    return std::max(lo, std::min(v, hi));
}
} // namespace

TrimRegion sanitizeTrimRegion(TrimRegion requested, int64_t totalSamples)
{
    if (totalSamples <= 0)
    {
        return TrimRegion{.startSample = 0, .endSample = 0};
    }

    requested.startSample = clampI64(requested.startSample, 0, totalSamples);
    requested.endSample = clampI64(requested.endSample, 0, totalSamples);

    if (requested.endSample <= requested.startSample)
    {
        // Prefer a single-sample region if possible.
        if (requested.startSample + 1 <= totalSamples)
        {
            requested.endSample = requested.startSample + 1;
        }
        else
        {
            // Degenerate: cannot grow beyond totalSamples.
            requested.endSample = requested.startSample;
        }
    }
    return requested;
}

bool isValidTrimRegion(const TrimRegion& region, int64_t totalSamples)
{
    if (totalSamples < 0)
    {
        return false;
    }
    if (region.startSample < 0 || region.startSample > totalSamples)
    {
        return false;
    }
    if (region.endSample < 0 || region.endSample > totalSamples)
    {
        return false;
    }
    if (region.endSample < region.startSample)
    {
        return false;
    }
    return true;
}

int64_t trimLengthSamples(const TrimRegion& region)
{
    return region.endSample - region.startSample;
}

FadeCounts computeFadeCounts(int64_t regionLengthSamples, int64_t requestedFadeInSamples, int64_t requestedFadeOutSamples)
{
    if (regionLengthSamples <= 0)
    {
        return FadeCounts{};
    }

    int64_t inCount = std::max<int64_t>(0, requestedFadeInSamples);
    int64_t outCount = std::max<int64_t>(0, requestedFadeOutSamples);

    inCount = clampI64(inCount, 0, regionLengthSamples);
    outCount = clampI64(outCount, 0, regionLengthSamples);

    if (inCount + outCount <= regionLengthSamples)
    {
        return FadeCounts{
            .fadeInSamples = inCount,
            .fadeOutSamples = outCount,
        };
    }

    // Clamp by ensuring inCount <= regionLength - outCount.
    // If still over, clamp out as well.
    outCount = clampI64(outCount, 0, regionLengthSamples);
    inCount = std::min(inCount, regionLengthSamples - outCount);
    if (inCount < 0)
    {
        inCount = 0;
    }

    if (inCount + outCount > regionLengthSamples)
    {
        outCount = regionLengthSamples - inCount;
    }

    return FadeCounts{
        .fadeInSamples = inCount,
        .fadeOutSamples = outCount,
    };
}
} // namespace padsmith::edit

