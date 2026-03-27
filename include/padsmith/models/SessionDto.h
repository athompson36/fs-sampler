#pragma once

#include <string>
#include <vector>

#include "padsmith/models/SessionModels.h"

namespace padsmith::models
{
struct SourceAudioFileDto
{
    std::string id;
    std::string path;
    std::string channelMode;
    double originalSampleRate{44100.0};
    double durationSeconds{0.0};
    std::string waveformCachePath;
};

struct DerivedSampleDto
{
    std::string id;
    std::string sourceFileId;
    int64_t startSample{0};
    int64_t endSample{0};
    int64_t fadeInSamples{0};
    int64_t fadeOutSamples{0};
    bool normalized{false};
    std::string rootNote;
    double bpm{0.0};
};

struct PadDto
{
    int index{0};
    std::string label;
    std::string color;
    std::string sampleId;
    int chokeGroup{0};
    std::string playbackMode;
};

struct KitDto
{
    std::string id;
    std::string name;
    std::vector<PadDto> pads;
};

struct SessionDto
{
    std::string sessionId;
    std::string name;
    std::string createdAtIso8601;
    double sampleRate{44100.0};
    std::vector<SourceAudioFileDto> sourceFiles;
    std::vector<DerivedSampleDto> derivedSamples;
    std::vector<KitDto> kits;
};

SessionDto toDto(const Session& session);
Session fromDto(const SessionDto& dto);
} // namespace padsmith::models
