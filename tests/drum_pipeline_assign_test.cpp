#include <vector>

#include "padsmith/dsp/DrumLayoutStrategy.h"

int main()
{
    using namespace padsmith::dsp;

    std::vector<float> buf(512, 0.0f);
    buf[100] = 1.0f;
    buf[300] = 0.8f;

    DrumPipelineParams pp;
    pp.onset.relativeThreshold = 0.1f;
    pp.onset.minSpacingSamples = 16;
    pp.segment.preAttackSamples = 1;
    pp.segment.postTailSamples = 2;
    pp.segment.minSegmentSamples = 1;

    DrumClassifierParams cp;
    cp.kickMinCrest = 1.5f;

    const std::vector<std::string> sampleIds{"sample-a", "sample-b"};
    const auto assigned = runDrumPipelineClassifiedAndAssignPads(buf, pp, cp, sampleIds);

    if (assigned.size() != 2)
    {
        return 1;
    }
    if (assigned[0].sampleId != "sample-a" || assigned[1].sampleId != "sample-b")
    {
        return 1;
    }
    // With current classifier tuning, both impulses classify as kick:
    // first gets kick slot 0, second falls back to next open slot.
    if (assigned[0].padIndex != 0 || assigned[1].padIndex != 1)
    {
        return 1;
    }

    return 0;
}
