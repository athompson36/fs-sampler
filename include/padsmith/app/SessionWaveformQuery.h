#pragma once

#include <optional>
#include <string>

#include "padsmith/dsp/WaveformOverview.h"
#include "padsmith/models/SessionModels.h"

namespace padsmith::app
{
class SessionWaveformQuery
{
public:
    explicit SessionWaveformQuery(const models::Session& session);

    std::optional<dsp::WaveformOverview> waveformForSourceFile(const std::string& sourceFileId) const;

private:
    const models::Session& session_;
};
} // namespace padsmith::app

