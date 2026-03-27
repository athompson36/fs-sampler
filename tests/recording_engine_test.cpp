#include "padsmith/audio/RecordingEngine.h"

int main()
{
    using namespace padsmith::audio;

    FakeRecordingEngine engine;
    if (engine.isRecording())
    {
        return 1;
    }

    const RecordingRequest request{
        .route = SelectedInputRoute{
            .deviceId = "dev-1",
            .mode = InputRouteMode::Stereo,
            .leftChannelIndex = 0,
            .rightChannelIndex = 1,
        },
        .sampleRate = 48000.0,
        .destinationPath = "/tmp/take.wav",
    };

    if (!engine.startRecording(request))
    {
        return 1;
    }
    if (!engine.isRecording())
    {
        return 1;
    }

    const auto active = engine.activeRequest();
    if (!active.has_value() || active->destinationPath != "/tmp/take.wav")
    {
        return 1;
    }

    if (engine.startRecording(request))
    {
        return 1;
    }

    const auto result = engine.stopRecording();
    if (!result.has_value())
    {
        return 1;
    }
    if (result->destinationPath != "/tmp/take.wav" || result->frameCount == 0)
    {
        return 1;
    }
    if (engine.isRecording())
    {
        return 1;
    }

    if (engine.stopRecording().has_value())
    {
        return 1;
    }
    return 0;
}
