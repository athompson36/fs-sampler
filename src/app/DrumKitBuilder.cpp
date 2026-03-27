#include "padsmith/app/DrumKitBuilder.h"

namespace padsmith::app
{
namespace
{
std::string labelToPadName(dsp::DrumLabel label)
{
    switch (label)
    {
    case dsp::DrumLabel::Kick:
        return "kick";
    case dsp::DrumLabel::Snare:
        return "snare";
    case dsp::DrumLabel::ClosedHat:
        return "closed_hat";
    case dsp::DrumLabel::OpenHat:
        return "open_hat";
    case dsp::DrumLabel::Clap:
        return "clap";
    case dsp::DrumLabel::LowTom:
        return "low_tom";
    case dsp::DrumLabel::MidTom:
        return "mid_tom";
    case dsp::DrumLabel::HighTom:
        return "high_tom";
    case dsp::DrumLabel::Rim:
        return "rim";
    case dsp::DrumLabel::Perc:
        return "perc";
    case dsp::DrumLabel::Crash:
        return "crash";
    case dsp::DrumLabel::Ride:
        return "ride";
    case dsp::DrumLabel::Fx:
        return "fx";
    case dsp::DrumLabel::Unknown:
    default:
        return "unknown";
    }
}
} // namespace

DrumKitBuildResult applyDrumAssignmentsToKit(
    models::Kit& kit,
    const std::vector<dsp::DrumPadAssignment>& assignments,
    const std::unordered_map<std::string, std::string>& sourceFileIdBySampleId)
{
    DrumKitBuildResult result;
    int nextDerivedIndex = 1;

    for (const auto& assignment : assignments)
    {
        if (!models::isValidPadIndex(assignment.padIndex))
        {
            continue;
        }

        const auto sourceIt = sourceFileIdBySampleId.find(assignment.sampleId);
        if (sourceIt == sourceFileIdBySampleId.end())
        {
            continue;
        }

        const std::string derivedId = "derived-" + std::to_string(nextDerivedIndex++);
        models::DerivedSample derived{
            .id = derivedId,
            .sourceFileId = sourceIt->second,
            .startSample = 0,
            .endSample = 0,
            .fadeInSamples = 0,
            .fadeOutSamples = 0,
            .normalized = false,
            .rootNote = {},
            .bpm = 0.0,
        };
        result.derivedSamples.push_back(derived);

        if (models::tryReplacePadSample(kit, assignment.padIndex, derivedId))
        {
            for (auto& pad : kit.pads)
            {
                if (pad.index == assignment.padIndex)
                {
                    pad.label = labelToPadName(assignment.label);
                    break;
                }
            }
            ++result.assignedPadCount;
        }
    }

    return result;
}

DrumKitPipelineBuildResult buildDrumKitFromAudio(
    const std::vector<float>& monoSamples,
    const dsp::DrumPipelineParams& pipelineParams,
    const dsp::DrumClassifierParams& classifierParams,
    const std::vector<std::string>& sampleIds,
    const std::unordered_map<std::string, std::string>& sourceFileIdBySampleId,
    const models::Kit& baseKit)
{
    DrumKitPipelineBuildResult result;
    result.kit = baseKit;
    result.assignments = dsp::runDrumPipelineClassifiedAndAssignPads(
        monoSamples,
        pipelineParams,
        classifierParams,
        sampleIds);

    const auto buildResult = applyDrumAssignmentsToKit(
        result.kit,
        result.assignments,
        sourceFileIdBySampleId);
    result.derivedSamples = buildResult.derivedSamples;
    return result;
}
} // namespace padsmith::app
