#include "padsmith/audio/AudioEngineFacade.h"

namespace padsmith::audio
{
AudioEngineFacade::AudioEngineFacade(
    std::unique_ptr<IAudioDeviceService> deviceService,
    std::unique_ptr<IRecordingEngine> recordingEngine,
    std::unique_ptr<IInputMonitor> inputMonitor)
    : deviceService_(std::move(deviceService))
    , recordingEngine_(std::move(recordingEngine))
    , inputMonitor_(std::move(inputMonitor))
{
}

std::vector<AudioDevice> AudioEngineFacade::enumerateInputDevices() const
{
    return deviceService_->enumerateInputDevices();
}

bool AudioEngineFacade::selectMonoInput(const std::string& deviceId, int channelIndex)
{
    return deviceService_->selectMonoInput(deviceId, channelIndex);
}

bool AudioEngineFacade::selectStereoInput(const std::string& deviceId, int leftChannelIndex, int rightChannelIndex)
{
    return deviceService_->selectStereoInputPair(deviceId, leftChannelIndex, rightChannelIndex);
}

SelectedInputRoute AudioEngineFacade::currentRoute() const
{
    return deviceService_->currentRoute();
}

bool AudioEngineFacade::startMonitoringSelectedInput()
{
    const auto route = currentRoute();
    if (route.deviceId.empty())
    {
        return false;
    }
    return inputMonitor_->start(route);
}

void AudioEngineFacade::stopMonitoring()
{
    inputMonitor_->stop();
}

bool AudioEngineFacade::isMonitoring() const
{
    return inputMonitor_->isMonitoring();
}

bool AudioEngineFacade::startRecording(const RecordingRequest& request)
{
    return recordingEngine_->startRecording(request);
}

std::optional<RecordingResult> AudioEngineFacade::stopRecording()
{
    return recordingEngine_->stopRecording();
}

bool AudioEngineFacade::isRecording() const
{
    return recordingEngine_->isRecording();
}
} // namespace padsmith::audio
