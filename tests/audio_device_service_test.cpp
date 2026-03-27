#include "padsmith/audio/AudioDeviceService.h"

int main()
{
    using namespace padsmith::audio;

    FakeAudioDeviceService service;
    service.setDevices({
        AudioDevice{
            .id = "dev-1",
            .name = "Interface 1",
            .inputChannels = {
                AudioInputChannel{.index = 0, .name = "In 1"},
                AudioInputChannel{.index = 1, .name = "In 2"},
                AudioInputChannel{.index = 2, .name = "In 3"},
            },
        },
        AudioDevice{
            .id = "dev-2",
            .name = "Interface 2",
            .inputChannels = {
                AudioInputChannel{.index = 0, .name = "L"},
                AudioInputChannel{.index = 1, .name = "R"},
            },
        },
    });

    const auto devices = service.enumerateInputDevices();
    if (devices.size() != 2)
    {
        return 1;
    }

    const auto mono = service.listMonoInputs("dev-1");
    if (mono.size() != 3 || mono.at(2).index != 2)
    {
        return 1;
    }

    const auto stereoPairs = service.listStereoInputPairs("dev-1");
    if (stereoPairs.size() != 1)
    {
        return 1;
    }
    if (stereoPairs.front().leftChannel.index != 0 || stereoPairs.front().rightChannel.index != 1)
    {
        return 1;
    }

    const bool selectedMono = service.selectMonoInput("dev-1", 2);
    if (!selectedMono)
    {
        return 1;
    }
    const auto routeMono = service.currentRoute();
    if (routeMono.mode != InputRouteMode::Mono || routeMono.leftChannelIndex != 2 || routeMono.rightChannelIndex != -1)
    {
        return 1;
    }

    const bool selectedStereo = service.selectStereoInputPair("dev-2", 0, 1);
    if (!selectedStereo)
    {
        return 1;
    }
    const auto routeStereo = service.currentRoute();
    if (routeStereo.mode != InputRouteMode::Stereo || routeStereo.leftChannelIndex != 0 || routeStereo.rightChannelIndex != 1)
    {
        return 1;
    }

    if (service.selectStereoInputPair("dev-2", 1, 0))
    {
        return 1;
    }
    if (service.selectMonoInput("missing", 0))
    {
        return 1;
    }
    return 0;
}
