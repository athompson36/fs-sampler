#include <cmath>
#include <string>
#include <vector>

#include "padsmith/app/SessionWaveformQuery.h"
#include "padsmith/dsp/WaveformOverview.h"
#include "padsmith/models/SessionModels.h"

int main()
{
    using namespace padsmith::app;
    using namespace padsmith::dsp;
    using namespace padsmith::models;

    Session session = makeDefaultSession("q-1", "Query", 44100.0);

    SourceAudioFile source;
    source.id = "src-q";
    source.path = "/tmp/src.wav";
    source.channelMode = ChannelMode::Mono;
    source.originalSampleRate = 4.0;

    // Populate waveform overview directly.
    std::vector<float> samples = {0.0f, 1.0f, -1.0f, 2.0f};
    const auto ov = makeWaveformOverview(samples, 2);
    source.waveformOverview = ov;
    session.sourceFiles.push_back(source);

    SessionWaveformQuery query(session);
    const auto fetched = query.waveformForSourceFile("src-q");
    if (!fetched.has_value())
    {
        return 1;
    }
    if (fetched->peakCount != 2 || fetched->peaks.size() != 2)
    {
        return 1;
    }
    if (std::fabs(fetched->peaks[0].min - 0.0f) > 0.0001f || std::fabs(fetched->peaks[0].max - 1.0f) > 0.0001f)
    {
        return 1;
    }

    const auto missing = query.waveformForSourceFile("nope");
    if (missing.has_value())
    {
        return 1;
    }

    return 0;
}

