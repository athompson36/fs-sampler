#include "padsmith/app/SessionImportUseCase.h"

#include <vector>

#include "padsmith/dsp/WaveformOverview.h"

namespace padsmith::app
{
SessionImportUseCase::SessionImportUseCase(
    models::Session& session,
    audio::IAudioFileImporter* importer,
    size_t waveformPeakCount,
    std::function<void()> beforeSessionMutate)
    : session_(session)
    , importer_(importer)
    , waveformPeakCount_(waveformPeakCount)
    , beforeSessionMutate_(std::move(beforeSessionMutate))
{
}

std::optional<models::SourceAudioFile> SessionImportUseCase::importFile(const std::string& filePath)
{
    if (importer_ == nullptr || filePath.empty())
    {
        return std::nullopt;
    }

    const auto importedOpt = importer_->importFile(filePath);
    if (!importedOpt.has_value())
    {
        return std::nullopt;
    }

    const auto& imported = importedOpt.value();
    if (imported.sampleRate <= 0.0 || imported.samples.empty())
    {
        return std::nullopt;
    }

    models::ChannelMode channelMode = imported.channelMode;

    // For stereo, `imported.samples` is assumed interleaved L/R.
    const size_t frames = (channelMode == models::ChannelMode::Stereo)
        ? (imported.samples.size() / 2)
        : imported.samples.size();

    if (frames == 0)
    {
        return std::nullopt;
    }

    const double durationSeconds = static_cast<double>(frames) / imported.sampleRate;

    // Create a mono sample stream for fast waveform caching.
    std::vector<float> monoSamples;
    monoSamples.reserve(frames);
    if (channelMode == models::ChannelMode::Stereo)
    {
        for (size_t i = 0; i < frames; ++i)
        {
            const float l = imported.samples.at(i * 2);
            const float r = imported.samples.at(i * 2 + 1);
            monoSamples.push_back((l + r) * 0.5f);
        }
    }
    else
    {
        monoSamples = imported.samples;
    }

    const auto waveformOverview = dsp::makeWaveformOverview(monoSamples, waveformPeakCount_);

    models::SourceAudioFile source{
        .id = "src-" + std::to_string(nextSourceFileCounter_++),
        .path = filePath,
        .channelMode = channelMode,
        .originalSampleRate = imported.sampleRate,
        .durationSeconds = durationSeconds,
        .waveformCachePath = {},
    };

    source.waveformOverview = waveformOverview;
    if (beforeSessionMutate_)
    {
        beforeSessionMutate_();
    }
    session_.sourceFiles.push_back(source);
    return source;
}
} // namespace padsmith::app

