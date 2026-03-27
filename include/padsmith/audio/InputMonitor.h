#pragma once

#include <optional>
#include <unordered_map>
#include <vector>

#include "padsmith/audio/AudioDeviceService.h"

namespace padsmith::audio
{
struct ChannelLevel
{
    int channelIndex{0};
    float level{0.0f};
};

class IInputMonitor
{
public:
    virtual ~IInputMonitor() = default;
    virtual bool start(const SelectedInputRoute& route) = 0;
    virtual void stop() = 0;
    virtual bool isMonitoring() const = 0;
    virtual float channelLevel(int channelIndex) const = 0;
    virtual std::vector<ChannelLevel> activeRouteLevels() const = 0;
};

class FakeInputMonitor final : public IInputMonitor
{
public:
    bool start(const SelectedInputRoute& route) override;
    void stop() override;
    bool isMonitoring() const override;
    float channelLevel(int channelIndex) const override;
    std::vector<ChannelLevel> activeRouteLevels() const override;

    void setChannelLevel(int channelIndex, float level);
    void setChannelLevels(const std::vector<ChannelLevel>& levels);

private:
    std::optional<SelectedInputRoute> activeRoute_;
    std::unordered_map<int, float> levelsByChannel_;
};
} // namespace padsmith::audio
