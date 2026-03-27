#include <cmath>

#include "padsmith/edit/DerivedSampleEditor.h"
#include "padsmith/models/SessionModels.h"

int main()
{
    using namespace padsmith::edit;
    using namespace padsmith::models;

    // Case 1: sanitize clamps and fade counts clamp to region length.
    DerivedSample sample1;
    TrimFadeEditRequest req1{
        .requestedTrim = TrimRegion{.startSample = -5, .endSample = 10},
        .requestedFadeInSamples = 80,
        .requestedFadeOutSamples = 50,
    };

    applyTrimFadeToDerivedSample(sample1, /*totalSamples=*/100, req1);

    if (sample1.startSample != 0 || sample1.endSample != 10)
    {
        return 1;
    }
    if (sample1.fadeInSamples != 0 || sample1.fadeOutSamples != 10)
    {
        return 1;
    }

    // Case 2: end < start becomes a minimal non-empty region (start..start+1).
    DerivedSample sample2;
    TrimFadeEditRequest req2{
        .requestedTrim = TrimRegion{.startSample = 50, .endSample = 40},
        .requestedFadeInSamples = 1,
        .requestedFadeOutSamples = 1,
    };
    applyTrimFadeToDerivedSample(sample2, /*totalSamples=*/100, req2);
    if (sample2.startSample != 50 || sample2.endSample != 51)
    {
        return 1;
    }
    if (sample2.fadeInSamples < 0 || sample2.fadeOutSamples < 0)
    {
        return 1;
    }
    if (sample2.fadeInSamples + sample2.fadeOutSamples != 1)
    {
        return 1;
    }

    // Case 3: normal region leaves fade counts unchanged when they fit.
    DerivedSample sample3;
    TrimFadeEditRequest req3{
        .requestedTrim = TrimRegion{.startSample = 20, .endSample = 70},
        .requestedFadeInSamples = 10,
        .requestedFadeOutSamples = 10,
    };
    applyTrimFadeToDerivedSample(sample3, /*totalSamples=*/100, req3);
    if (sample3.startSample != 20 || sample3.endSample != 70)
    {
        return 1;
    }
    if (sample3.fadeInSamples != 10 || sample3.fadeOutSamples != 10)
    {
        return 1;
    }

    return 0;
}

