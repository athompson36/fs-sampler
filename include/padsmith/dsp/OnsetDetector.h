#pragma once

#include <cstdint>
#include <vector>

namespace padsmith::dsp
{
// Energy-based onset detection (Milestone 4 baseline): local maxima on per-sample energy,
// adaptive threshold vs peak energy, greedy merge by strength with minimum spacing.
struct OnsetDetectorParams
{
    // Detection threshold = peakEnergy * relativeThreshold (0..1).
    float relativeThreshold{0.1f};
    // Minimum sample distance between reported onsets after merge.
    int64_t minSpacingSamples{64};
};

// Mono float samples, typically interleaved-sum or mono channel.
// Returns onset sample indices sorted by time.
std::vector<int64_t> detectOnsets(const std::vector<float>& monoSamples, const OnsetDetectorParams& params);
} // namespace padsmith::dsp
