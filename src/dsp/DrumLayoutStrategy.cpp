#include "padsmith/dsp/DrumLayoutStrategy.h"

#include <array>

namespace padsmith::dsp
{
namespace
{
int preferredPadIndex(DrumLabel label)
{
    switch (label)
    {
    case DrumLabel::Kick:
        return 0;
    case DrumLabel::Snare:
        return 1;
    case DrumLabel::ClosedHat:
        return 2;
    case DrumLabel::OpenHat:
        return 3;
    case DrumLabel::LowTom:
        return 4;
    case DrumLabel::MidTom:
        return 5;
    case DrumLabel::HighTom:
        return 6;
    case DrumLabel::Clap:
        return 7;
    case DrumLabel::Rim:
        return 8;
    case DrumLabel::Perc:
        return 9;
    case DrumLabel::Crash:
        return 12;
    case DrumLabel::Ride:
        return 13;
    case DrumLabel::Fx:
        return 14;
    case DrumLabel::Unknown:
    default:
        return 15;
    }
}

int firstOpenPad(const std::array<bool, 16>& occupied)
{
    for (int i = 0; i < 16; ++i)
    {
        if (!occupied[i])
        {
            return i;
        }
    }
    return -1;
}
} // namespace

std::vector<DrumPadAssignment> assignDrumHitsToPads(
    const std::vector<DrumLabeledHit>& hits,
    const std::vector<std::string>& sampleIds)
{
    const size_t n = hits.size() < sampleIds.size() ? hits.size() : sampleIds.size();
    std::vector<DrumPadAssignment> out;
    out.reserve(n);

    std::array<bool, 16> occupied{};

    for (size_t i = 0; i < n; ++i)
    {
        const auto& hit = hits[i];
        int pad = preferredPadIndex(hit.label);
        if (pad < 0 || pad >= 16 || occupied[pad])
        {
            pad = firstOpenPad(occupied);
        }
        if (pad < 0)
        {
            break;
        }

        occupied[pad] = true;
        out.push_back(DrumPadAssignment{
            .sampleId = sampleIds[i],
            .label = hit.label,
            .padIndex = pad,
        });
    }

    return out;
}

std::vector<DrumPadAssignment> runDrumPipelineClassifiedAndAssignPads(
    const std::vector<float>& monoSamples,
    const DrumPipelineParams& pipelineParams,
    const DrumClassifierParams& classifierParams,
    const std::vector<std::string>& sampleIds)
{
    const auto labeled = runDrumPipelineClassified(monoSamples, pipelineParams, classifierParams);
    return assignDrumHitsToPads(labeled, sampleIds);
}
} // namespace padsmith::dsp
