#include "padsmith/dsp/DrumPipeline.h"

#include <cstddef>
#include <cstdint>

namespace padsmith::dsp
{
std::vector<DrumHitCandidate> runDrumPipeline(const std::vector<float>& monoSamples, const DrumPipelineParams& params)
{
    if (monoSamples.empty())
    {
        return {};
    }

    const int64_t total = static_cast<int64_t>(monoSamples.size());
    const std::vector<int64_t> onsets = detectOnsets(monoSamples, params.onset);

    std::vector<DrumHitCandidate> out;
    out.reserve(onsets.size());

    for (const int64_t onset : onsets)
    {
        const auto segOpt = extractSegmentForOnset(total, onset, params.segment);
        if (!segOpt.has_value())
        {
            continue;
        }
        const AudioSegment seg = segOpt.value();

        std::vector<float> slice;
        const int64_t len = seg.endSampleExclusive - seg.startSample;
        if (len <= 0)
        {
            continue;
        }
        slice.reserve(static_cast<size_t>(len));
        for (int64_t i = seg.startSample; i < seg.endSampleExclusive; ++i)
        {
            slice.push_back(monoSamples[static_cast<size_t>(i)]);
        }

        const auto featOpt = extractSegmentFeatures(slice);
        if (!featOpt.has_value())
        {
            continue;
        }

        out.push_back(DrumHitCandidate{
            .onsetSample = onset,
            .segment = seg,
            .features = featOpt.value(),
        });
    }

    return out;
}

std::vector<DrumLabeledHit> runDrumPipelineClassified(
    const std::vector<float>& monoSamples,
    const DrumPipelineParams& pipelineParams,
    const DrumClassifierParams& classifierParams)
{
    const auto hits = runDrumPipeline(monoSamples, pipelineParams);
    std::vector<DrumLabeledHit> labeled;
    labeled.reserve(hits.size());

    for (const auto& hit : hits)
    {
        labeled.push_back(DrumLabeledHit{
            .hit = hit,
            .label = classifyDrumHit(hit.features, classifierParams),
        });
    }
    return labeled;
}
} // namespace padsmith::dsp
