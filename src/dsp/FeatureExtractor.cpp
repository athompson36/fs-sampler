#include "padsmith/dsp/FeatureExtractor.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace padsmith::dsp
{
std::optional<SegmentFeatures> extractSegmentFeatures(const std::vector<float>& monoSegment)
{
    if (monoSegment.empty())
    {
        return std::nullopt;
    }

    double sumSq = 0.0;
    float peak = 0.0f;
    for (float s : monoSegment)
    {
        const double d = static_cast<double>(s);
        sumSq += d * d;
        const float a = std::fabs(s);
        peak = std::max(peak, a);
    }

    const double meanSq = sumSq / static_cast<double>(monoSegment.size());
    const float rms = static_cast<float>(std::sqrt(meanSq));

    size_t crossings = 0;
    for (size_t i = 1; i < monoSegment.size(); ++i)
    {
        const float a = monoSegment[i - 1];
        const float b = monoSegment[i];
        if ((a >= 0.0f && b < 0.0f) || (a < 0.0f && b >= 0.0f))
        {
            ++crossings;
        }
    }

    const size_t intervals = monoSegment.size() > 1 ? monoSegment.size() - 1 : 1;
    const float zcr = static_cast<float>(static_cast<double>(crossings) / static_cast<double>(intervals));

    return SegmentFeatures{
        .rms = rms,
        .peak = peak,
        .zeroCrossingRate = zcr,
    };
}
} // namespace padsmith::dsp
