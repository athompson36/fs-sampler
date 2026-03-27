#include <cmath>
#include <vector>

#include "padsmith/dsp/DrumPipeline.h"

int main()
{
    using namespace padsmith::dsp;

    if (!runDrumPipeline({}, DrumPipelineParams{}).empty())
    {
        return 1;
    }

    std::vector<float> buf(512, 0.0f);
    buf[300] = 1.0f;

    DrumPipelineParams p;
    p.onset.relativeThreshold = 0.1f;
    p.onset.minSpacingSamples = 8;
    p.segment.preAttackSamples = 2;
    p.segment.postTailSamples = 3;
    p.segment.minSegmentSamples = 1;

    const auto hits = runDrumPipeline(buf, p);
    if (hits.size() != 1)
    {
        return 1;
    }
    if (hits[0].onsetSample != 300)
    {
        return 1;
    }
    if (hits[0].segment.startSample != 298 || hits[0].segment.endSampleExclusive != 304)
    {
        return 1;
    }
    if (std::fabs(hits[0].features.peak - 1.0f) > 1e-4f)
    {
        return 1;
    }

    return 0;
}
