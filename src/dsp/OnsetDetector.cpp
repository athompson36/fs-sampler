#include "padsmith/dsp/OnsetDetector.h"

#include <algorithm>

namespace padsmith::dsp
{
namespace
{
bool isLocalMaximumEnergy(const std::vector<float>& energy, size_t i)
{
    const float e = energy[i];
    if (i > 0 && energy[i - 1] > e)
    {
        return false;
    }
    if (i + 1 < energy.size() && energy[i + 1] > e)
    {
        return false;
    }
    return true;
}
} // namespace

std::vector<int64_t> detectOnsets(const std::vector<float>& monoSamples, const OnsetDetectorParams& params)
{
    if (monoSamples.empty())
    {
        return {};
    }

    const float rel = std::max(0.0f, std::min(1.0f, params.relativeThreshold));
    const int64_t minSpace = std::max<int64_t>(0, params.minSpacingSamples);

    std::vector<float> energy;
    energy.reserve(monoSamples.size());
    float peak = 0.0f;
    for (float s : monoSamples)
    {
        const float e = s * s;
        energy.push_back(e);
        peak = std::max(peak, e);
    }

    constexpr float kEpsilon = 1e-20f;
    if (peak < kEpsilon)
    {
        return {};
    }

    const float threshold = peak * rel;

    struct Candidate
    {
        int64_t index{0};
        float strength{0.0f};
    };
    std::vector<Candidate> candidates;
    for (size_t i = 0; i < energy.size(); ++i)
    {
        if (energy[i] < threshold)
        {
            continue;
        }
        if (!isLocalMaximumEnergy(energy, i))
        {
            continue;
        }
        candidates.push_back(Candidate{
            .index = static_cast<int64_t>(i),
            .strength = energy[i],
        });
    }

    if (candidates.empty())
    {
        return {};
    }

    std::sort(
        candidates.begin(),
        candidates.end(),
        [](const Candidate& a, const Candidate& b) {
            if (a.strength != b.strength)
            {
                return a.strength > b.strength;
            }
            return a.index < b.index;
        });

    std::vector<int64_t> picked;
    picked.reserve(candidates.size());
    for (const auto& c : candidates)
    {
        bool ok = true;
        for (int64_t p : picked)
        {
            const int64_t d = c.index > p ? c.index - p : p - c.index;
            if (d < minSpace)
            {
                ok = false;
                break;
            }
        }
        if (ok)
        {
            picked.push_back(c.index);
        }
    }

    std::sort(picked.begin(), picked.end());
    return picked;
}
} // namespace padsmith::dsp
