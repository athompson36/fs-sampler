#include "padsmith/models/SessionDto.h"
#include "padsmith/models/SessionJson.h"
#include "padsmith/models/SessionModels.h"

int main()
{
    using namespace padsmith::models;

    Session session = makeDefaultSession("session-json", "JSON Test", 48000.0);
    session.createdAtIso8601 = "2026-03-26T12:00:00Z";
    session.sourceFiles.push_back(SourceAudioFile{
        .id = "src-a",
        .path = "/path/with\"quote.wav",
        .channelMode = ChannelMode::Mono,
        .originalSampleRate = 48000.0,
        .durationSeconds = 2.5,
        .waveformCachePath = "",
    });
    session.kits.push_back(makeDefaultKit("kit-x", "Kit"));

    const SessionDto dto = toDto(session);
    const std::string json = serializeSessionDtoToJson(dto);
    if (json.empty())
    {
        return 1;
    }

    const auto parsed = deserializeSessionDtoFromJson(json);
    if (!parsed.has_value())
    {
        return 1;
    }

    const Session roundTrip = fromDto(parsed.value());
    if (roundTrip.sessionId != "session-json" || roundTrip.sampleRate != 48000.0)
    {
        return 1;
    }
    if (roundTrip.sourceFiles.size() != 1 || roundTrip.sourceFiles.front().path != "/path/with\"quote.wav")
    {
        return 1;
    }
    if (roundTrip.kits.size() != 1 || roundTrip.kits.front().pads.size() != 16)
    {
        return 1;
    }

    return 0;
}
