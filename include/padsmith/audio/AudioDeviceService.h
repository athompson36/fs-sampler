#pragma once

#include <optional>
#include <string>
#include <vector>

namespace padsmith::audio
{
struct AudioInputChannel
{
    int index{0};
    std::string name;
};

struct AudioInputPair
{
    AudioInputChannel leftChannel;
    AudioInputChannel rightChannel;
};

struct AudioDevice
{
    std::string id;
    std::string name;
    std::vector<AudioInputChannel> inputChannels;
};

enum class InputRouteMode
{
    Mono,
    Stereo
};

struct SelectedInputRoute
{
    std::string deviceId;
    InputRouteMode mode{InputRouteMode::Mono};
    int leftChannelIndex{-1};
    int rightChannelIndex{-1};
};

class IAudioDeviceService
{
public:
    virtual ~IAudioDeviceService() = default;
    virtual std::vector<AudioDevice> enumerateInputDevices() const = 0;
    virtual std::vector<AudioInputChannel> listMonoInputs(const std::string& deviceId) const = 0;
    virtual std::vector<AudioInputPair> listStereoInputPairs(const std::string& deviceId) const = 0;
    virtual bool selectMonoInput(const std::string& deviceId, int channelIndex) = 0;
    virtual bool selectStereoInputPair(const std::string& deviceId, int leftChannelIndex, int rightChannelIndex) = 0;
    virtual SelectedInputRoute currentRoute() const = 0;
};

class FakeAudioDeviceService final : public IAudioDeviceService
{
public:
    void setDevices(std::vector<AudioDevice> devices);

    std::vector<AudioDevice> enumerateInputDevices() const override;
    std::vector<AudioInputChannel> listMonoInputs(const std::string& deviceId) const override;
    std::vector<AudioInputPair> listStereoInputPairs(const std::string& deviceId) const override;
    bool selectMonoInput(const std::string& deviceId, int channelIndex) override;
    bool selectStereoInputPair(const std::string& deviceId, int leftChannelIndex, int rightChannelIndex) override;
    SelectedInputRoute currentRoute() const override;

private:
    const AudioDevice* findDevice(const std::string& deviceId) const;
    bool hasChannel(const AudioDevice& device, int channelIndex) const;

    std::vector<AudioDevice> devices_;
    std::optional<SelectedInputRoute> selectedRoute_;
};
} // namespace padsmith::audio
