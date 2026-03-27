#include "padsmith/dsp/WaveformOverview.h"

#include <algorithm>

namespace padsmith::dsp
{
WaveformOverview makeWaveformOverview(const std::vector<float>& samples, size_t peakCount)
{
    WaveformOverview overview;
    overview.peakCount = peakCount;

    if (peakCount == 0)
    {
        return overview;
    }

    overview.peaks.resize(peakCount);
    if (samples.empty())
    {
        return overview;
    }

    const size_t n = samples.size();
    for (size_t i = 0; i < peakCount; ++i)
    {
        const size_t start = (i * n) / peakCount;
        const size_t end = ((i + 1) * n) / peakCount;

        if (end <= start)
        {
            overview.peaks[i] = WaveformPeak{.min = 0.0f, .max = 0.0f};
            continue;
        }

        float minV = samples[start];
        float maxV = samples[start];
        for (size_t j = start; j < end; ++j)
        {
            minV = std::min(minV, samples[j]);
            maxV = std::max(maxV, samples[j]);
        }
        overview.peaks[i] = WaveformPeak{
            .min = minV,
            .max = maxV,
        };
    }

    return overview;
}
} // namespace padsmith::dsp

