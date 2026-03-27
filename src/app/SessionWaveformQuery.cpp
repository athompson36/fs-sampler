#include "padsmith/app/SessionWaveformQuery.h"

namespace padsmith::app
{
SessionWaveformQuery::SessionWaveformQuery(const models::Session& session)
    : session_(session)
{
}

std::optional<dsp::WaveformOverview> SessionWaveformQuery::waveformForSourceFile(const std::string& sourceFileId) const
{
    for (const auto& source : session_.sourceFiles)
    {
        if (source.id == sourceFileId)
        {
            return source.waveformOverview;
        }
    }
    return std::nullopt;
}
} // namespace padsmith::app

