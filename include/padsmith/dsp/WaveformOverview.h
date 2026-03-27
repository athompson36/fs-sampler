#pragma once

#include <cstddef>
#include <vector>

namespace padsmith::dsp
{
struct WaveformPeak
{
    float min{0.0f};
    float max{0.0f};
};

struct WaveformOverview
{
    std::vector<WaveformPeak> peaks;
    size_t peakCount{0};
};

// Downsamples a 1D mono waveform into fixed-count min/max peaks for fast rendering.
// The function is deterministic and side-effect free.
WaveformOverview makeWaveformOverview(const std::vector<float>& samples, size_t peakCount);
} // namespace padsmith::dsp

