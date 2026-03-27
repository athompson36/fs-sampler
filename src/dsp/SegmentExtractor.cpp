#include "padsmith/dsp/SegmentExtractor.h"

#include <algorithm>
#include <optional>

namespace padsmith::dsp
{
namespace
{
int64_t clampI64(int64_t v, int64_t lo, int64_t hi)
{
    return std::max(lo, std::min(v, hi));
}
} // namespace

std::optional<AudioSegment> extractSegmentForOnset(
    int64_t totalSamples,
    int64_t onsetIndex,
    const SegmentExtractorParams& params)
{
    if (totalSamples <= 0)
    {
        return std::nullopt;
    }
    if (onsetIndex < 0 || onsetIndex >= totalSamples)
    {
        return std::nullopt;
    }

    const int64_t pre = std::max<int64_t>(0, params.preAttackSamples);
    const int64_t post = std::max<int64_t>(0, params.postTailSamples);
    const int64_t minLen = std::max<int64_t>(1, params.minSegmentSamples);

    int64_t start = onsetIndex - pre;
    int64_t endExclusive = onsetIndex + 1 + post;

    start = clampI64(start, 0, totalSamples);
    endExclusive = clampI64(endExclusive, 0, totalSamples);

    if (endExclusive <= start)
    {
        return std::nullopt;
    }
    if (endExclusive - start < minLen)
    {
        return std::nullopt;
    }

    return AudioSegment{
        .startSample = start,
        .endSampleExclusive = endExclusive,
    };
}

std::vector<AudioSegment> extractSegments(
    int64_t totalSamples,
    const std::vector<int64_t>& onsetIndices,
    const SegmentExtractorParams& params)
{
    if (totalSamples <= 0)
    {
        return {};
    }

    std::vector<AudioSegment> out;
    out.reserve(onsetIndices.size());

    for (int64_t onset : onsetIndices)
    {
        const auto seg = extractSegmentForOnset(totalSamples, onset, params);
        if (seg.has_value())
        {
            out.push_back(seg.value());
        }
    }

    return out;
}
} // namespace padsmith::dsp
