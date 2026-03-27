#pragma once

#include <memory>
#include <optional>
#include <vector>

#include "padsmith/audio/AudioDeviceService.h"
#include "padsmith/audio/InputMonitor.h"
#include "padsmith/audio/RecordingEngine.h"

namespace padsmith::audio
{
class AudioEngineFacade
{
public:
    AudioEngineFacade(
        std::unique_ptr<IAudioDeviceService> deviceService,
        std::unique_ptr<IRecordingEngine> recordingEngine,
        std::unique_ptr<IInputMonitor> inputMonitor);

    std::vector<AudioDevice> enumerateInputDevices() const;
    bool selectMonoInput(const std::string& deviceId, int channelIndex);
    bool selectStereoInput(const std::string& deviceId, int leftChannelIndex, int rightChannelIndex);
    SelectedInputRoute currentRoute() const;

    bool startMonitoringSelectedInput();
    void stopMonitoring();
    bool isMonitoring() const;

    bool startRecording(const RecordingRequest& request);
    std::optional<RecordingResult> stopRecording();
    bool isRecording() const;

private:
    std::unique_ptr<IAudioDeviceService> deviceService_;
    std::unique_ptr<IRecordingEngine> recordingEngine_;
    std::unique_ptr<IInputMonitor> inputMonitor_;
};
} // namespace padsmith::audio
