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

private:
    juce::AudioFormatManager formatManager_;
};
} // namespace padsmith::gui
