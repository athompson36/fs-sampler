#pragma once

#include <string>
#include <vector>

#include "padsmith/dsp/DrumPipeline.h"

namespace padsmith::dsp
{
struct DrumPadAssignment
{
    std::string sampleId;
    DrumLabel label{DrumLabel::Unknown};
    int padIndex{-1};
};

// Assign classified hits to pads using PRD default layout, then fallback to next open pad.
// `sampleIds` should align with `hits` by index; extra entries are ignored.
std::vector<DrumPadAssignment> assignDrumHitsToPads(
    const std::vector<DrumLabeledHit>& hits,
    const std::vector<std::string>& sampleIds);

// Convenience: run full pipeline + classification + pad assignment in one call.
std::vector<DrumPadAssignment> runDrumPipelineClassifiedAndAssignPads(
    const std::vector<float>& monoSamples,
    const DrumPipelineParams& pipelineParams,
    const DrumClassifierParams& classifierParams,
    const std::vector<std::string>& sampleIds);
} // namespace padsmith::dsp
