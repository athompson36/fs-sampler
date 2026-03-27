#include <vector>

#include "padsmith/dsp/OnsetDetector.h"

int main()
{
    using namespace padsmith::dsp;

    // Silence -> no onsets
    std::vector<float> silence(256, 0.0f);
    OnsetDetectorParams params{.relativeThreshold = 0.1f, .minSpacingSamples = 8};
    if (!detectOnsets(silence, params).empty())
    {
        return 1;
    }

    // Single impulse in the middle
    std::vector<float> one(512, 0.0f);
    one[300] = 1.0f;
    const auto a = detectOnsets(one, params);
    if (a.size() != 1 || a[0] != 300)
    {
        return 1;
    }

    // Two separated impulses
    std::vector<float> two(512, 0.0f);
    two[100] = 0.8f;
    two[250] = 1.0f;
    params.minSpacingSamples = 64;
    const auto b = detectOnsets(two, params);
    if (b.size() != 2 || b[0] != 100 || b[1] != 250)
    {
        return 1;
    }

    // Close duplicates: keep stronger / first after greedy merge
    std::vector<float> close(512, 0.0f);
    close[100] = 1.0f;
    close[105] = 0.95f;
    params.minSpacingSamples = 32;
    const auto c = detectOnsets(close, params);
    if (c.size() != 1)
    {
        return 1;
    }
    if (c[0] != 100)
    {
        return 1;
    }

    return 0;
}
