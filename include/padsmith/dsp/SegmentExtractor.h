#pragma once

#include <cstdint>
#include <optional>
#include <vector>

namespace padsmith::dsp
{
// Half-open sample range [startSample, endSampleExclusive) into a mono buffer.
struct AudioSegment
{
    int64_t startSample{0};
    int64_t endSampleExclusive{0};
};

struct SegmentExtractorParams
{
    // Samples before onset index to include (widens segment start).
    int64_t preAttackSamples{0};
    // Samples after the onset sample to include (does not count the onset sample itself).
    int64_t postTailSamples{0};
    // Drop segments with (end - start) < minSegmentSamples after clamping.
    int64_t minSegmentSamples{1};
};

// Single onset → segment (same rules as extractSegments per index).
std::optional<AudioSegment> extractSegmentForOnset(
    int64_t totalSamples,
    int64_t onsetIndex,
    const SegmentExtractorParams& params);

// Build segments from onset indices (e.g. from detectOnsets). Segments are clamped to [0, totalSamples)
// and filtered by min length. Order matches onset order.
std::vector<AudioSegment> extractSegments(
    int64_t totalSamples,
    const std::vector<int64_t>& onsetIndices,
    const SegmentExtractorParams& params);
} // namespace padsmith::dsp
