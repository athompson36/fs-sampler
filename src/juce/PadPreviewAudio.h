#pragma once

#include <memory>

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>

#include "padsmith/models/SessionModels.h"

namespace padsmith::gui
{
// Plays the derived sample on a pad through the default audio output device.
class PadPreviewAudio final
{
public:
    PadPreviewAudio();
    ~PadPreviewAudio();

    PadPreviewAudio(const PadPreviewAudio&) = delete;
    PadPreviewAudio& operator=(const PadPreviewAudio&) = delete;

    void playPad(const padsmith::models::Session& session, int padIndex);
    void stop();

private:
    juce::AudioFormatManager formatManager_;
    juce::TimeSliceThread readAheadThread_;
    juce::AudioDeviceManager deviceManager_;
    juce::AudioSourcePlayer audioSourcePlayer_;
    juce::AudioTransportSource transportSource_;
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource_;
};
} // namespace padsmith::gui
