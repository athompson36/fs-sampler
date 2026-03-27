#pragma once

#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "padsmith/models/SessionModels.h"

namespace padsmith::audio
{
struct ImportedAudio
{
    std::vector<float> samples;
    double sampleRate{44100.0};
    models::ChannelMode channelMode{models::ChannelMode::Mono};
};

class IAudioFileImporter
{
public:
    virtual ~IAudioFileImporter() = default;
    virtual std::optional<ImportedAudio> importFile(const std::string& filePath) = 0;
};

class FakeAudioFileImporter final : public IAudioFileImporter
{
public:
    void setImport(const std::string& filePath, ImportedAudio audio);
    std::optional<ImportedAudio> importFile(const std::string& filePath) override;

private:
    std::unordered_map<std::string, ImportedAudio> importsByPath_;
};
} // namespace padsmith::audio

