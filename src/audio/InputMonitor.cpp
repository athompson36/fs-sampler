#include "padsmith/audio/InputMonitor.h"

namespace padsmith::audio
{
bool FakeInputMonitor::start(const SelectedInputRoute& route)
{
    if (route.deviceId.empty() || route.leftChannelIndex < 0)
    {
        return false;
    }
    if (route.mode == InputRouteMode::Stereo && route.rightChannelIndex < 0)
    {
        return false;
    }
    activeRoute_ = route;
    return true;
}

void FakeInputMonitor::stop()
{
    activeRoute_.reset();
}

bool FakeInputMonitor::isMonitoring() const
{
    return activeRoute_.has_value();
}

float FakeInputMonitor::channelLevel(int channelIndex) const
{
    const auto it = levelsByChannel_.find(channelIndex);
    if (it == levelsByChannel_.end())
    {
        return 0.0f;
    }
    return it->second;
}

std::vector<ChannelLevel> FakeInputMonitor::activeRouteLevels() const
{
    if (!activeRoute_.has_value())
    {
        return {};
    }

    std::vector<ChannelLevel> levels;
    levels.push_back(ChannelLevel{
        .channelIndex = activeRoute_->leftChannelIndex,
        .level = channelLevel(activeRoute_->leftChannelIndex),
    });

    if (activeRoute_->mode == InputRouteMode::Stereo && activeRoute_->rightChannelIndex >= 0)
    {
        levels.push_back(ChannelLevel{
            .channelIndex = activeRoute_->rightChannelIndex,
            .level = channelLevel(activeRoute_->rightChannelIndex),
        });
    }
    return levels;
}

void FakeInputMonitor::setChannelLevel(int channelIndex, float level)
{
    levelsByChannel_[channelIndex] = level;
}

void FakeInputMonitor::setChannelLevels(const std::vector<ChannelLevel>& levels)
{
    for (const auto& entry : levels)
    {
        levelsByChannel_[entry.channelIndex] = entry.level;
    }
}
} // namespace padsmith::audio
