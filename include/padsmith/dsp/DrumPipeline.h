#pragma once

#include <vector>

#include "padsmith/dsp/DrumClassifier.h"
#include "padsmith/dsp/FeatureExtractor.h"
#include "padsmith/dsp/OnsetDetector.h"
#include "padsmith/dsp/SegmentExtractor.h"

namespace padsmith::dsp
{
struct DrumPipelineParams
{
    OnsetDetectorParams onset;
    SegmentExtractorParams segment;
};

struct DrumHitCandidate
{
    int64_t onsetSample{0};
    AudioSegment segment;
    SegmentFeatures features;
};

struct DrumLabeledHit
{
    DrumHitCandidate hit;
    DrumLabel label{DrumLabel::Unknown};
};

// Mono buffer: detect onsets → cut segments → extract time-domain features per hit.
// Order follows onset detection order (time-sorted).
std::vector<DrumHitCandidate> runDrumPipeline(const std::vector<float>& monoSamples, const DrumPipelineParams& params);

// Same pipeline + heuristic label assignment per hit.
std::vector<DrumLabeledHit> runDrumPipelineClassified(
    const std::vector<float>& monoSamples,
    const DrumPipelineParams& pipelineParams,
    const DrumClassifierParams& classifierParams = {});
} // namespace padsmith::dsp
