#include <vector>
#include <cmath>

#include "padsmith/dsp/WaveformOverview.h"

int main()
{
    using namespace padsmith::dsp;

    std::vector<float> samples = {0.0f, 1.0f, -1.0f, 2.0f};
    auto ov = makeWaveformOverview(samples, 2);
    if (ov.peakCount != 2 || ov.peaks.size() != 2)
    {
        return 1;
    }

    // Bucket 0: samples[0..2) => {0.0, 1.0}
    if (std::fabs(ov.peaks[0].min - 0.0f) > 0.0001f || std::fabs(ov.peaks[0].max - 1.0f) > 0.0001f)
    {
        return 1;
    }

    // Bucket 1: samples[2..4) => {-1.0, 2.0}
    if (std::fabs(ov.peaks[1].min + 1.0f) > 0.0001f || std::fabs(ov.peaks[1].max - 2.0f) > 0.0001f)
    {
        return 1;
    }

    auto emptyOv = makeWaveformOverview({}, 8);
    if (emptyOv.peaks.size() != 8)
    {
        return 1;
    }

    auto zeroPeaks = makeWaveformOverview(samples, 0);
    if (!zeroPeaks.peaks.empty() || zeroPeaks.peakCount != 0)
    {
        return 1;
    }

    return 0;
}

