#include "padsmith/models/SessionDto.h"

namespace padsmith::models
{
namespace
{
std::string toChannelModeString(ChannelMode mode)
{
    return mode == ChannelMode::Stereo ? "stereo" : "mono";
}

ChannelMode channelModeFromString(const std::string& mode)
{
    return mode == "stereo" ? ChannelMode::Stereo : ChannelMode::Mono;
}

std::string toPlaybackModeString(PlaybackMode mode)
{
    return mode == PlaybackMode::Gated ? "gated" : "one_shot";
}

PlaybackMode playbackModeFromString(const std::string& mode)
{
    return mode == "gated" ? PlaybackMode::Gated : PlaybackMode::OneShot;
}
} // namespace

SessionDto toDto(const Session& session)
{
    SessionDto dto;
    dto.sessionId = session.sessionId;
    dto.name = session.name;
    dto.createdAtIso8601 = session.createdAtIso8601;
    dto.sampleRate = session.sampleRate;

    dto.sourceFiles.reserve(session.sourceFiles.size());
    for (const auto& source : session.sourceFiles)
    {
        dto.sourceFiles.push_back(SourceAudioFileDto{
            .id = source.id,
            .path = source.path,
            .channelMode = toChannelModeString(source.channelMode),
            .originalSampleRate = source.originalSampleRate,
            .durationSeconds = source.durationSeconds,
            .waveformCachePath = source.waveformCachePath,
        });
    }

    dto.derivedSamples.reserve(session.derivedSamples.size());
    for (const auto& ds : session.derivedSamples)
    {
        dto.derivedSamples.push_back(DerivedSampleDto{
            .id = ds.id,
            .sourceFileId = ds.sourceFileId,
            .startSample = ds.startSample,
            .endSample = ds.endSample,
            .fadeInSamples = ds.fadeInSamples,
            .fadeOutSamples = ds.fadeOutSamples,
            .normalized = ds.normalized,
            .rootNote = ds.rootNote,
            .bpm = ds.bpm,
        });
    }

    dto.kits.reserve(session.kits.size());
    for (const auto& kit : session.kits)
    {
        KitDto kitDto;
        kitDto.id = kit.id;
        kitDto.name = kit.name;
        kitDto.pads.reserve(kit.pads.size());
        for (const auto& pad : kit.pads)
        {
            kitDto.pads.push_back(PadDto{
                .index = pad.index,
                .label = pad.label,
                .color = pad.color,
                .sampleId = pad.sampleId,
                .chokeGroup = pad.chokeGroup,
                .playbackMode = toPlaybackModeString(pad.playbackMode),
            });
        }
        dto.kits.push_back(kitDto);
    }

    return dto;
}

Session fromDto(const SessionDto& dto)
{
    Session session;
    session.sessionId = dto.sessionId;
    session.name = dto.name;
    session.createdAtIso8601 = dto.createdAtIso8601;
    session.sampleRate = dto.sampleRate;

    session.sourceFiles.reserve(dto.sourceFiles.size());
    for (const auto& sourceDto : dto.sourceFiles)
    {
        session.sourceFiles.push_back(SourceAudioFile{
            .id = sourceDto.id,
            .path = sourceDto.path,
            .channelMode = channelModeFromString(sourceDto.channelMode),
            .originalSampleRate = sourceDto.originalSampleRate,
            .durationSeconds = sourceDto.durationSeconds,
            .waveformCachePath = sourceDto.waveformCachePath,
        });
    }

    session.derivedSamples.reserve(dto.derivedSamples.size());
    for (const auto& dsDto : dto.derivedSamples)
    {
        session.derivedSamples.push_back(DerivedSample{
            .id = dsDto.id,
            .sourceFileId = dsDto.sourceFileId,
            .startSample = dsDto.startSample,
            .endSample = dsDto.endSample,
            .fadeInSamples = dsDto.fadeInSamples,
            .fadeOutSamples = dsDto.fadeOutSamples,
            .normalized = dsDto.normalized,
            .rootNote = dsDto.rootNote,
            .bpm = dsDto.bpm,
        });
    }

    session.kits.reserve(dto.kits.size());
    for (const auto& kitDto : dto.kits)
    {
        Kit kit;
        kit.id = kitDto.id;
        kit.name = kitDto.name;
        kit.pads.reserve(kitDto.pads.size());
        for (const auto& padDto : kitDto.pads)
        {
            kit.pads.push_back(Pad{
                .index = padDto.index,
                .label = padDto.label,
                .color = padDto.color,
                .sampleId = padDto.sampleId,
                .chokeGroup = padDto.chokeGroup,
                .playbackMode = playbackModeFromString(padDto.playbackMode),
            });
        }
        session.kits.push_back(kit);
    }

    return session;
}
} // namespace padsmith::models
