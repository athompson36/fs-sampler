#include "padsmith/audio/AudioDeviceService.h"
#include "padsmith/audio/AudioEngineFacade.h"
#include "padsmith/audio/InputMonitor.h"
#include "padsmith/audio/RecordingEngine.h"

int main()
{
    using namespace padsmith::audio;

    auto deviceService = std::make_unique<FakeAudioDeviceService>();
    auto recordingEngine = std::make_unique<FakeRecordingEngine>();
    auto inputMonitor = std::make_unique<FakeInputMonitor>();

    deviceService->setDevices({
        AudioDevice{
            .id = "dev-1",
            .name = "Primary",
            .inputChannels = {
                AudioInputChannel{.index = 0, .name = "L"},
                AudioInputChannel{.index = 1, .name = "R"},
            },
        },
    });

    AudioEngineFacade facade(std::move(deviceService), std::move(recordingEngine), std::move(inputMonitor));

    if (!facade.selectStereoInput("dev-1", 0, 1))
    {
        return 1;
    }
    if (!facade.startMonitoringSelectedInput())
    {
        return 1;
    }

    const RecordingRequest req{
        .route = facade.currentRoute(),
        .sampleRate = 48000.0,
        .destinationPath = "/tmp/facade.wav",
    };
    if (!facade.startRecording(req))
    {
        return 1;
    }
    if (!facade.isRecording())
    {
        return 1;
    }

    const auto result = facade.stopRecording();
    if (!result.has_value() || result->destinationPath != "/tmp/facade.wav")
    {
        return 1;
    }

    facade.stopMonitoring();
    if (facade.isMonitoring())
    {
        return 1;
    }

    if (facade.selectMonoInput("missing", 0))
    {
        return 1;
    }
    return 0;
}
