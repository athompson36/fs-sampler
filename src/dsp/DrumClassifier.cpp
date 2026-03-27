#include "padsmith/dsp/DrumClassifier.h"

namespace padsmith::dsp
{
namespace
{
float crestFactor(const SegmentFeatures& f, float epsilon)
{
    return f.peak / (f.rms + epsilon);
}
} // namespace

DrumLabel classifyDrumHit(const SegmentFeatures& features, const DrumClassifierParams& params)
{
    if (features.rms < params.silenceRms)
    {
        return DrumLabel::Unknown;
    }

    const float crest = crestFactor(features, params.crestEpsilon);
    const float z = features.zeroCrossingRate;

    if (z >= params.closedHatMinZcr)
    {
        return DrumLabel::ClosedHat;
    }
    if (z >= params.openHatMinZcr && z < params.openHatMaxZcr)
    {
        return DrumLabel::OpenHat;
    }
    if (z >= params.crashMinZcr && z < params.crashMaxZcr)
    {
        return DrumLabel::Crash;
    }
    if (z >= params.clapMinZcr && z < params.clapMaxZcr)
    {
        return DrumLabel::Clap;
    }
    if (z >= params.rideMinZcr && z < params.rideMaxZcr)
    {
        return DrumLabel::Ride;
    }

    if (z <= params.kickMaxZcr && crest >= params.kickMinCrest)
    {
        return DrumLabel::Kick;
    }

    if (z >= params.snareMinZcr && z < params.snareMaxZcr && crest >= params.snareMinCrest && crest < params.snareMaxCrest)
    {
        return DrumLabel::Snare;
    }

    if (z <= params.lowTomMaxZcr && crest >= params.lowTomMinCrest && crest < params.lowTomMaxCrest)
    {
        return DrumLabel::LowTom;
    }
    if (z <= params.midTomMaxZcr && crest >= params.midTomMinCrest && crest < params.midTomMaxCrest)
    {
        return DrumLabel::MidTom;
    }
    if (z <= params.highTomMaxZcr && crest >= params.highTomMinCrest && crest < params.highTomMaxCrest)
    {
        return DrumLabel::HighTom;
    }

    if (z <= params.rimMaxZcr && crest <= params.rimMaxCrest)
    {
        return DrumLabel::Rim;
    }

    if (crest >= params.fxMinCrest)
    {
        return DrumLabel::Fx;
    }

    return DrumLabel::Perc;
}
} // namespace padsmith::dsp
