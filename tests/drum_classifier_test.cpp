#include "padsmith/dsp/DrumClassifier.h"

int main()
{
    using namespace padsmith::dsp;

    SegmentFeatures f{};

    if (classifyDrumHit(f) != DrumLabel::Unknown)
    {
        return 1;
    }

    f = {.rms = 0.1f, .peak = 0.1f, .zeroCrossingRate = 0.43f};
    if (classifyDrumHit(f) != DrumLabel::ClosedHat)
    {
        return 1;
    }

    f = {.rms = 0.1f, .peak = 0.1f, .zeroCrossingRate = 0.38f};
    if (classifyDrumHit(f) != DrumLabel::OpenHat)
    {
        return 1;
    }

    f = {.rms = 0.1f, .peak = 0.1f, .zeroCrossingRate = 0.31f};
    if (classifyDrumHit(f) != DrumLabel::Crash)
    {
        return 1;
    }

    f = {.rms = 0.1f, .peak = 0.1f, .zeroCrossingRate = 0.27f};
    if (classifyDrumHit(f) != DrumLabel::Clap)
    {
        return 1;
    }

    f = {.rms = 0.1f, .peak = 0.1f, .zeroCrossingRate = 0.255f};
    if (classifyDrumHit(f) != DrumLabel::Ride)
    {
        return 1;
    }

    f = {.rms = 0.1f, .peak = 1.2f, .zeroCrossingRate = 0.05f};
    if (classifyDrumHit(f) != DrumLabel::Kick)
    {
        return 1;
    }

    f = {.rms = 0.1f, .peak = 0.7f, .zeroCrossingRate = 0.2f};
    if (classifyDrumHit(f) != DrumLabel::Snare)
    {
        return 1;
    }

    f = {.rms = 0.1f, .peak = 0.8f, .zeroCrossingRate = 0.12f};
    if (classifyDrumHit(f) != DrumLabel::LowTom)
    {
        return 1;
    }

    f = {.rms = 0.1f, .peak = 0.65f, .zeroCrossingRate = 0.12f};
    if (classifyDrumHit(f) != DrumLabel::MidTom)
    {
        return 1;
    }

    f = {.rms = 0.1f, .peak = 0.5f, .zeroCrossingRate = 0.12f};
    if (classifyDrumHit(f) != DrumLabel::HighTom)
    {
        return 1;
    }

    f = {.rms = 0.1f, .peak = 0.3f, .zeroCrossingRate = 0.08f};
    if (classifyDrumHit(f) != DrumLabel::Rim)
    {
        return 1;
    }

    f = {.rms = 0.1f, .peak = 1.5f, .zeroCrossingRate = 0.18f};
    if (classifyDrumHit(f) != DrumLabel::Fx)
    {
        return 1;
    }

    f = {.rms = 0.1f, .peak = 0.2f, .zeroCrossingRate = 0.18f};
    if (classifyDrumHit(f) != DrumLabel::Perc)
    {
        return 1;
    }

    return 0;
}
