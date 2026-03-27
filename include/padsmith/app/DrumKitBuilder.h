#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "padsmith/dsp/DrumLayoutStrategy.h"
#include "padsmith/models/SessionModels.h"

namespace padsmith::app
{
struct DrumKitBuildResult
{
    std::vector<models::DerivedSample> derivedSamples;
    int assignedPadCount{0};
};

struct DrumKitPipelineBuildResult
{
    models::Kit kit;
    std::vector<models::DerivedSample> derivedSamples;
    std::vector<dsp::DrumPadAssignment> assignments;
};

// Apply DSP drum pad assignments to an existing Kit and create corresponding DerivedSample entries.
// `sourceFileIdBySampleId` maps DSP sample ids to session source file ids.
DrumKitBuildResult applyDrumAssignmentsToKit(
    models::Kit& kit,
    const std::vector<dsp::DrumPadAssignment>& assignments,
    const std::unordered_map<std::string, std::string>& sourceFileIdBySampleId);

// Top-level convenience: run DSP drum pipeline + classification + pad assignment, then build kit data.
DrumKitPipelineBuildResult buildDrumKitFromAudio(
    const std::vector<float>& monoSamples,
    const dsp::DrumPipelineParams& pipelineParams,
    const dsp::DrumClassifierParams& classifierParams,
    const std::vector<std::string>& sampleIds,
    const std::unordered_map<std::string, std::string>& sourceFileIdBySampleId,
    const models::Kit& baseKit);
} // namespace padsmith::app
