#include "padsmith/audio/AudioFileImporter.h"

namespace padsmith::audio
{
void FakeAudioFileImporter::setImport(const std::string& filePath, ImportedAudio audio)
{
    importsByPath_[filePath] = std::move(audio);
}

std::optional<ImportedAudio> FakeAudioFileImporter::importFile(const std::string& filePath)
{
    const auto it = importsByPath_.find(filePath);
    if (it == importsByPath_.end())
    {
        return std::nullopt;
    }
    return it->second;
}
} // namespace padsmith::audio

