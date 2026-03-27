#include "padsmith/dsp/SegmentExtractor.h"

#include <vector>

int main()
{
    using namespace padsmith::dsp;

    // Empty onsets -> empty segments
    if (!extractSegments(100, {}, SegmentExtractorParams{}).empty())
    {
        return 1;
    }

    // Single onset: pre=2 post=3 -> [onset-2, onset+4) exclusive end = onset+4
    const std::vector<int64_t> onsets{10};
    SegmentExtractorParams p;
    p.preAttackSamples = 2;
    p.postTailSamples = 3;
    p.minSegmentSamples = 1;
    const auto a = extractSegments(100, onsets, p);
    if (a.size() != 1 || a[0].startSample != 8 || a[0].endSampleExclusive != 14)
    {
        return 1;
    }

    // Clamp start at 0
    const std::vector<int64_t> onsets2{1};
    p.preAttackSamples = 10;
    p.postTailSamples = 0;
    const auto b = extractSegments(100, onsets2, p);
    if (b.size() != 1 || b[0].startSample != 0 || b[0].endSampleExclusive != 2)
    {
        return 1;
    }

    // Clamp end at totalSamples
    p.preAttackSamples = 0;
    p.postTailSamples = 5;
    const std::vector<int64_t> onsets3{98};
    const auto c = extractSegments(100, onsets3, p);
    if (c.size() != 1 || c[0].startSample != 98 || c[0].endSampleExclusive != 100)
    {
        return 1;
    }

    // Reject too short after clamp
    p.minSegmentSamples = 50;
    const auto d = extractSegments(10, std::vector<int64_t>{5}, p);
    if (!d.empty())
    {
        return 1;
    }

    return 0;
}
