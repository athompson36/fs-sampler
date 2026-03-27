#include "padsmith/models/SessionDto.h"
#include "padsmith/models/SessionModels.h"

int main()
{
    using namespace padsmith::models;

    Session session = makeDefaultSession("session-42", "DTO Test", 44100.0);
    session.createdAtIso8601 = "2026-03-26T00:00:00Z";
    session.sourceFiles.push_back(SourceAudioFile{
        .id = "src-01",
        .path = "/tmp/audio.wav",
        .channelMode = ChannelMode::Stereo,
        .originalSampleRate = 48000.0,
        .durationSeconds = 4.2,
        .waveformCachePath = "/tmp/audio.waveform",
    });
    session.kits.push_back(makeDefaultKit("kit-1", "Default"));

    SessionDto dto = toDto(session);
    if (dto.sessionId != "session-42" || dto.sampleRate != 44100.0)
    {
        return 1;
    }
    if (dto.sourceFiles.size() != 1 || dto.kits.size() != 1)
    {
        return 1;
    }

    Session roundTrip = fromDto(dto);
    if (roundTrip.sessionId != session.sessionId)
    {
        return 1;
    }
    if (roundTrip.sourceFiles.empty() || roundTrip.sourceFiles.front().path != "/tmp/audio.wav")
    {
        return 1;
    }
    if (roundTrip.kits.empty() || roundTrip.kits.front().pads.size() != 16)
    {
        return 1;
    }
    return 0;
}
