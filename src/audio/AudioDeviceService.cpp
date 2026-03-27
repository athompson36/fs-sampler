#include "padsmith/audio/AudioDeviceService.h"

namespace padsmith::audio
{
void FakeAudioDeviceService::setDevices(std::vector<AudioDevice> devices)
{
    devices_ = std::move(devices);
}

std::vector<AudioDevice> FakeAudioDeviceService::enumerateInputDevices() const
{
    return devices_;
}

std::vector<AudioInputChannel> FakeAudioDeviceService::listMonoInputs(const std::string& deviceId) const
{
    const AudioDevice* device = findDevice(deviceId);
    if (device == nullptr)
    {
        return {};
    }
    return device->inputChannels;
}

std::vector<AudioInputPair> FakeAudioDeviceService::listStereoInputPairs(const std::string& deviceId) const
{
    const AudioDevice* device = findDevice(deviceId);
    if (device == nullptr)
    {
        return {};
    }

    std::vector<AudioInputPair> pairs;
    for (size_t i = 1; i < device->inputChannels.size(); i += 2)
    {
        const auto& left = device->inputChannels[i - 1];
        const auto& right = device->inputChannels[i];
        if ((right.index - left.index) == 1)
        {
            pairs.push_back(AudioInputPair{
                .leftChannel = left,
                .rightChannel = right,
            });
        }
    }
    return pairs;
}

bool FakeAudioDeviceService::selectMonoInput(const std::string& deviceId, int channelIndex)
{
    const AudioDevice* device = findDevice(deviceId);
    if (device == nullptr || !hasChannel(*device, channelIndex))
    {
        return false;
    }

    selectedRoute_ = SelectedInputRoute{
        .deviceId = deviceId,
        .mode = InputRouteMode::Mono,
        .leftChannelIndex = channelIndex,
        .rightChannelIndex = -1,
    };
    return true;
}

bool FakeAudioDeviceService::selectStereoInputPair(const std::string& deviceId, int leftChannelIndex, int rightChannelIndex)
{
    const AudioDevice* device = findDevice(deviceId);
    if (device == nullptr)
    {
        return false;
    }
    if (leftChannelIndex < 0 || rightChannelIndex < 0 || rightChannelIndex != leftChannelIndex + 1)
    {
        return false;
    }
    if (!hasChannel(*device, leftChannelIndex) || !hasChannel(*device, rightChannelIndex))
    {
        return false;
    }

    selectedRoute_ = SelectedInputRoute{
        .deviceId = deviceId,
        .mode = InputRouteMode::Stereo,
        .leftChannelIndex = leftChannelIndex,
        .rightChannelIndex = rightChannelIndex,
    };
    return true;
}

SelectedInputRoute FakeAudioDeviceService::currentRoute() const
{
    if (selectedRoute_.has_value())
    {
        return selectedRoute_.value();
    }

    return SelectedInputRoute{};
}

const AudioDevice* FakeAudioDeviceService::findDevice(const std::string& deviceId) const
{
    for (const auto& device : devices_)
    {
        if (device.id == deviceId)
        {
            return &device;
        }
    }
    return nullptr;
}

bool FakeAudioDeviceService::hasChannel(const AudioDevice& device, int channelIndex) const
{
    for (const auto& channel : device.inputChannels)
    {
        if (channel.index == channelIndex)
        {
            return true;
        }
    }
    return false;
}
} // namespace padsmith::audio
