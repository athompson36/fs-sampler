#include <unordered_map>
#include <vector>

#include "padsmith/app/DrumKitBuilder.h"

int main()
{
    using namespace padsmith::app;
    using namespace padsmith::dsp;
    using namespace padsmith::models;

    std::vector<float> mono(512, 0.0f);
    mono[100] = 1.0f;
    mono[300] = 0.9f;

    DrumPipelineParams pp;
    pp.onset.relativeThreshold = 0.1f;
    pp.onset.minSpacingSamples = 16;
    pp.segment.preAttackSamples = 1;
    pp.segment.postTailSamples = 2;
    pp.segment.minSegmentSamples = 1;

    DrumClassifierParams cp;
    cp.kickMinCrest = 1.5f;

    const std::vector<std::string> sampleIds{"sample-a", "sample-b"};
    const std::unordered_map<std::string, std::string> sourceBySample{
        {"sample-a", "src-a"},
        {"sample-b", "src-b"},
    };

    Kit baseKit = makeDefaultKit("kit-p", "Pipeline Kit");

    const auto built = buildDrumKitFromAudio(
        mono,
        pp,
        cp,
        sampleIds,
        sourceBySample,
        baseKit);

    if (built.assignments.size() != 2)
    {
        return 1;
    }
    if (built.derivedSamples.size() != 2)
    {
        return 1;
    }
    if (built.kit.pads[0].sampleId.empty() || built.kit.pads[1].sampleId.empty())
    {
        return 1;
    }
    if (built.derivedSamples[0].sourceFileId != "src-a" || built.derivedSamples[1].sourceFileId != "src-b")
    {
        return 1;
    }

    return 0;
}
