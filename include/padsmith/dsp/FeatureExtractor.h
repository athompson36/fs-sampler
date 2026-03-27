#pragma once

#include <optional>
#include <vector>

namespace padsmith::dsp
{
// Time-domain features for one mono segment (Milestone 4 baseline; spectral features later).
struct SegmentFeatures
{
    float rms{0.0f};
    float peak{0.0f};
    // Fraction of adjacent sample pairs with a sign change (0..1).
    float zeroCrossingRate{0.0f};
};

// Returns nullopt if segment is empty.
std::optional<SegmentFeatures> extractSegmentFeatures(const std::vector<float>& monoSegment);
} // namespace padsmith::dsp
