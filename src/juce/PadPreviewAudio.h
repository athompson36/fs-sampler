#pragma once

#include <functional>
#include <memory>

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>

#include "padsmith/models/SessionModels.h"

namespace padsmith::gui
{
// Plays the derived sample on a pad through the default audio output device.
class PadPreviewAudio final : private juce::ChangeListener
{
public:
    PadPreviewAudio();
    ~PadPreviewAudio() override;

    PadPreviewAudio(const PadPreviewAudio&) = delete;
    PadPreviewAudio& operator=(const PadPreviewAudio&) = delete;

    void playPad(const padsmith::models::Session& session, int padIndex, const std::string& kitId = {});
    void stop();

    bool isPreviewPlaying() const { return transportSource_.isPlaying(); }

    std::function<void(bool isPlaying)> onPlayingChanged;

private:
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;
    void postPlayingState();

    juce::AudioFormatManager formatManager_;
    juce::TimeSliceThread readAheadThread_;
    juce::AudioDeviceManager deviceManager_;
    juce::AudioSourcePlayer audioSourcePlayer_;
    juce::AudioTransportSource transportSource_;
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource_;
};
} // namespace padsmith::gui
