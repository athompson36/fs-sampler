#include <vector>

#include "padsmith/dsp/DrumLayoutStrategy.h"

int main()
{
    using namespace padsmith::dsp;

    std::vector<DrumLabeledHit> hits{
        DrumLabeledHit{.label = DrumLabel::Kick},
        DrumLabeledHit{.label = DrumLabel::Snare},
        DrumLabeledHit{.label = DrumLabel::ClosedHat},
        DrumLabeledHit{.label = DrumLabel::Kick}, // collision with first kick preferred slot
        DrumLabeledHit{.label = DrumLabel::Crash},
        DrumLabeledHit{.label = DrumLabel::Unknown},
    };

    const std::vector<std::string> sampleIds{
        "s-kick-1",
        "s-snare-1",
        "s-hat-1",
        "s-kick-2",
        "s-crash-1",
        "s-unk-1",
    };

    const auto assigned = assignDrumHitsToPads(hits, sampleIds);
    if (assigned.size() != 6)
    {
        return 1;
    }

    if (assigned[0].padIndex != 0 || assigned[1].padIndex != 1 || assigned[2].padIndex != 2)
    {
        return 1;
    }

    // second kick falls back to next open pad (3, because 0/1/2 occupied)
    if (assigned[3].padIndex != 3)
    {
        return 1;
    }

    if (assigned[4].padIndex != 12)
    {
        return 1;
    }

    // unknown prefers 15 when available
    if (assigned[5].padIndex != 15)
    {
        return 1;
    }

    return 0;
}
