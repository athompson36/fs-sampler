#include "JuceAudioFileImporter.h"

#include "padsmith/models/SessionModels.h"

namespace padsmith::gui
{
JuceAudioFileImporter::JuceAudioFileImporter()
{
    formatManager_.registerBasicFormats();
}

bool JuceAudioFileImporter::canImportFile(const juce::File& file) const
{
    if (!file.existsAsFile())
    {
        return false;
    }

    return formatManager_.findFormatForFileExtension(file.getFileExtension()) != nullptr;
}

std::optional<audio::ImportedAudio> JuceAudioFileImporter::importFile(const std::string& filePath)
{
    const juce::File file(juce::String{filePath});
    if (!file.existsAsFile())
    {
        return std::nullopt;
    }

    std::unique_ptr<juce::AudioFormatReader> reader(formatManager_.createReaderFor(file));
    if (reader == nullptr || reader->lengthInSamples <= 0 || reader->sampleRate <= 0.0)
    {
        return std::nullopt;
    }

    const int numCh = juce::jmax(1, static_cast<int>(reader->numChannels));
    const auto numFrames = static_cast<juce::int64>(reader->lengthInSamples);
    juce::AudioBuffer<float> buffer(numCh, static_cast<int>(numFrames));
    if (!reader->read(&buffer, 0, static_cast<int>(numFrames), 0, true, true))
    {
        return std::nullopt;
    }

    audio::ImportedAudio out;
    out.sampleRate = reader->sampleRate;

    if (numCh == 1)
    {
        out.channelMode = models::ChannelMode::Mono;
        const float* p = buffer.getReadPointer(0);
        out.samples.assign(p, p + numFrames);
    }
    else
    {
        out.channelMode = models::ChannelMode::Stereo;
        const float* l = buffer.getReadPointer(0);
        const float* r = buffer.getReadPointer(juce::jmin(1, numCh - 1));
        out.samples.reserve(static_cast<size_t>(numFrames) * 2);
        for (juce::int64 i = 0; i < numFrames; ++i)
        {
            out.samples.push_back(l[i]);
            out.samples.push_back(r[i]);
        }
    }

    return out;
}
} // namespace padsmith::gui
