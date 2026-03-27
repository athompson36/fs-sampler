#pragma once

#include "padsmith/dsp/FeatureExtractor.h"

namespace padsmith::dsp
{
// PRD V1 drum taxonomy (time-domain heuristic; spectral features can refine later).
enum class DrumLabel : int
{
    Unknown = 0,
    Kick,
    Snare,
    ClosedHat,
    OpenHat,
    Clap,
    LowTom,
    MidTom,
    HighTom,
    Rim,
    Perc,
    Crash,
    Ride,
    Fx,
};

struct DrumClassifierParams
{
    float silenceRms{1e-8f};
    float crestEpsilon{1e-9f};

    float closedHatMinZcr{0.42f};

    float openHatMinZcr{0.34f};
    float openHatMaxZcr{0.42f};

    float crashMinZcr{0.28f};
    float crashMaxZcr{0.34f};

    float clapMinZcr{0.26f};
    float clapMaxZcr{0.28f};

    float rideMinZcr{0.25f};
    float rideMaxZcr{0.26f};

    float kickMaxZcr{0.12f};
    float kickMinCrest{9.5f};

    float snareMinZcr{0.15f};
    float snareMaxZcr{0.25f};
    float snareMinCrest{5.0f};
    float snareMaxCrest{11.0f};

    float lowTomMaxZcr{0.14f};
    float lowTomMinCrest{7.0f};
    float lowTomMaxCrest{9.5f};

    float midTomMaxZcr{0.16f};
    float midTomMinCrest{5.5f};
    float midTomMaxCrest{7.5f};

    float highTomMaxZcr{0.18f};
    float highTomMinCrest{4.0f};
    float highTomMaxCrest{6.5f};

    float rimMaxZcr{0.10f};
    float rimMaxCrest{4.5f};

    float fxMinCrest{12.0f};
};

DrumLabel classifyDrumHit(const SegmentFeatures& features, const DrumClassifierParams& params = {});
} // namespace padsmith::dsp
