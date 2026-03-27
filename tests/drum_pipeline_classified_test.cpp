#include <vector>

#include "padsmith/dsp/DrumPipeline.h"

int main()
{
    using namespace padsmith::dsp;

    std::vector<float> buf(512, 0.0f);
    buf[120] = 1.0f;
    buf[350] = 0.9f;

    DrumPipelineParams p;
    p.onset.relativeThreshold = 0.1f;
    p.onset.minSpacingSamples = 32;
    p.segment.preAttackSamples = 1;
    p.segment.postTailSamples = 2;
    p.segment.minSegmentSamples = 1;

    DrumClassifierParams c;
    c.kickMinCrest = 1.5f;

    const auto labeled = runDrumPipelineClassified(buf, p, c);
    if (labeled.size() != 2)
    {
        return 1;
    }

    if (labeled[0].hit.onsetSample != 120 || labeled[1].hit.onsetSample != 350)
    {
        return 1;
    }

    // Short impulse-dominant segments classify as kick with this threshold tuning.
    if (labeled[0].label != DrumLabel::Kick || labeled[1].label != DrumLabel::Kick)
    {
        return 1;
    }

    return 0;
}
