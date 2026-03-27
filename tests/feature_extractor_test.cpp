#include <cmath>
#include <vector>

#include "padsmith/dsp/FeatureExtractor.h"

int main()
{
    using namespace padsmith::dsp;

    if (extractSegmentFeatures({}).has_value())
    {
        return 1;
    }

    const std::vector<float> flat = {0.5f, 0.5f, 0.5f, 0.5f};
    const auto a = extractSegmentFeatures(flat);
    if (!a.has_value())
    {
        return 1;
    }
    if (std::fabs(a->peak - 0.5f) > 1e-5f || std::fabs(a->rms - 0.5f) > 1e-5f)
    {
        return 1;
    }
    if (a->zeroCrossingRate != 0.0f)
    {
        return 1;
    }

    const std::vector<float> alt = {1.0f, -1.0f, 1.0f, -1.0f};
    const auto b = extractSegmentFeatures(alt);
    if (!b.has_value() || b->zeroCrossingRate <= 0.5f)
    {
        return 1;
    }

    const std::vector<float> noise = {0.01f, -0.01f, 0.02f, -0.02f};
    const auto c = extractSegmentFeatures(noise);
    if (!c.has_value() || c->peak < 0.019f)
    {
        return 1;
    }

    return 0;
}
