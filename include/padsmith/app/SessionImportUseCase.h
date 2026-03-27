#pragma once

#include <functional>
#include <optional>
#include <string>

#include "padsmith/audio/AudioFileImporter.h"
#include "padsmith/models/SessionModels.h"

namespace padsmith::app
{
class SessionImportUseCase
{
public:
    SessionImportUseCase(
        models::Session& session,
        audio::IAudioFileImporter* importer,
        size_t waveformPeakCount,
        std::function<void()> beforeSessionMutate = {});

    std::optional<models::SourceAudioFile> importFile(const std::string& filePath);

private:
    models::Session& session_;
    audio::IAudioFileImporter* importer_{nullptr};
    uint64_t nextSourceFileCounter_{1};
    size_t waveformPeakCount_{512};
    std::function<void()> beforeSessionMutate_;
};
} // namespace padsmith::app

