#pragma once

#include <juce_audio_formats/juce_audio_formats.h>

#include "padsmith/audio/AudioFileImporter.h"

namespace padsmith::gui
{
// Reads audio via JUCE (WAV, AIFF, FLAC, etc.); implements padsmith_core's importer interface.
class JuceAudioFileImporter final : public audio::IAudioFileImporter
{
public:
    JuceAudioFileImporter();
    std::optional<audio::ImportedAudio> importFile(const std::string& filePath) override;

    [[nodiscard]] juce::String importWildcards() const { return formatManager_.getWildcardForAllFormats(); }
    [[nodiscard]] bool canImportFile(const juce::File& file) const;

private:
    juce::AudioFormatManager formatManager_;
};
} // namespace padsmith::gui
