#include <cmath>

#include "padsmith/edit/TrimFadeMath.h"

int main()
{
    using namespace padsmith::edit;

    const int64_t total = 100;
    TrimRegion requested1{.startSample = -5, .endSample = 10};
    const TrimRegion sanitized1 = sanitizeTrimRegion(requested1, total);
    if (!isValidTrimRegion(sanitized1, total))
    {
        return 1;
    }
    if (sanitized1.startSample != 0 || sanitized1.endSample != 10)
    {
        return 1;
    }

    TrimRegion requested2{.startSample = 20, .endSample = 10};
    const TrimRegion sanitized2 = sanitizeTrimRegion(requested2, total);
    if (!isValidTrimRegion(sanitized2, total))
    {
        return 1;
    }
    if (sanitized2.startSample != 20 || sanitized2.endSample != 21)
    {
        return 1;
    }

    TrimRegion requested3{.startSample = 99, .endSample = 0};
    const TrimRegion sanitized3 = sanitizeTrimRegion(requested3, total);
    if (!isValidTrimRegion(sanitized3, total))
    {
        return 1;
    }
    if (sanitized3.startSample != 99 || sanitized3.endSample != 100)
    {
        return 1;
    }

    const FadeCounts fc = computeFadeCounts(100, 80, 50);
    if (fc.fadeInSamples + fc.fadeOutSamples != 100)
    {
        return 1;
    }
    if (fc.fadeInSamples != 50 || fc.fadeOutSamples != 50)
    {
        return 1;
    }

    const FadeCounts fc2 = computeFadeCounts(10, 0, 100);
    if (fc2.fadeInSamples != 0 || fc2.fadeOutSamples != 10)
    {
        return 1;
    }

    return 0;
}

