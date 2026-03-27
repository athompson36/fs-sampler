#include "padsmith/audio/InputMonitor.h"

int main()
{
    using namespace padsmith::audio;

    FakeInputMonitor monitor;
    if (monitor.isMonitoring())
    {
        return 1;
    }

    const SelectedInputRoute monoRoute{
        .deviceId = "dev-1",
        .mode = InputRouteMode::Mono,
        .leftChannelIndex = 2,
        .rightChannelIndex = -1,
    };

    if (!monitor.start(monoRoute))
    {
        return 1;
    }
    if (!monitor.isMonitoring())
    {
        return 1;
    }

    monitor.setChannelLevel(2, 0.42f);
    if (monitor.channelLevel(2) < 0.41f || monitor.channelLevel(2) > 0.43f)
    {
        return 1;
    }
    if (monitor.channelLevel(3) != 0.0f)
    {
        return 1;
    }

    const auto monoLevels = monitor.activeRouteLevels();
    if (monoLevels.size() != 1 || monoLevels.front().channelIndex != 2)
    {
        return 1;
    }

    monitor.stop();
    if (monitor.isMonitoring())
    {
        return 1;
    }
    if (!monitor.activeRouteLevels().empty())
    {
        return 1;
    }

    const SelectedInputRoute stereoRoute{
        .deviceId = "dev-1",
        .mode = InputRouteMode::Stereo,
        .leftChannelIndex = 0,
        .rightChannelIndex = 1,
    };
    if (!monitor.start(stereoRoute))
    {
        return 1;
    }
    monitor.setChannelLevels({
        ChannelLevel{.channelIndex = 0, .level = 0.1f},
        ChannelLevel{.channelIndex = 1, .level = 0.9f},
    });

    const auto stereoLevels = monitor.activeRouteLevels();
    if (stereoLevels.size() != 2)
    {
        return 1;
    }
    if (stereoLevels.at(0).channelIndex != 0 || stereoLevels.at(1).channelIndex != 1)
    {
        return 1;
    }
    if (stereoLevels.at(1).level < 0.89f)
    {
        return 1;
    }

    return 0;
}
