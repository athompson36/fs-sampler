#include "padsmith/models/SessionJson.h"

#include <nlohmann/json.hpp>

namespace padsmith::models
{
namespace
{
constexpr int kSchemaVersion = 1;

nlohmann::json padToJson(const PadDto& p)
{
    return nlohmann::json{
        {"index", p.index},
        {"label", p.label},
        {"color", p.color},
        {"sampleId", p.sampleId},
        {"chokeGroup", p.chokeGroup},
        {"playbackMode", p.playbackMode},
    };
}

PadDto padFromJson(const nlohmann::json& j)
{
    PadDto p;
    p.index = j.at("index").get<int>();
    p.label = j.at("label").get<std::string>();
    p.color = j.at("color").get<std::string>();
    p.sampleId = j.at("sampleId").get<std::string>();
    p.chokeGroup = j.at("chokeGroup").get<int>();
    p.playbackMode = j.at("playbackMode").get<std::string>();
    return p;
}

nlohmann::json kitToJson(const KitDto& k)
{
    nlohmann::json pads = nlohmann::json::array();
    for (const auto& pad : k.pads)
    {
        pads.push_back(padToJson(pad));
    }
    return nlohmann::json{
        {"id", k.id},
        {"name", k.name},
        {"pads", std::move(pads)},
    };
}

KitDto kitFromJson(const nlohmann::json& j)
{
    KitDto k;
    k.id = j.at("id").get<std::string>();
    k.name = j.at("name").get<std::string>();
    for (const auto& item : j.at("pads"))
    {
        k.pads.push_back(padFromJson(item));
    }
    return k;
}

nlohmann::json sourceToJson(const SourceAudioFileDto& s)
{
    return nlohmann::json{
        {"id", s.id},
        {"path", s.path},
        {"channelMode", s.channelMode},
        {"originalSampleRate", s.originalSampleRate},
        {"durationSeconds", s.durationSeconds},
        {"waveformCachePath", s.waveformCachePath},
    };
}

SourceAudioFileDto sourceFromJson(const nlohmann::json& j)
{
    SourceAudioFileDto s;
    s.id = j.at("id").get<std::string>();
    s.path = j.at("path").get<std::string>();
    s.channelMode = j.at("channelMode").get<std::string>();
    s.originalSampleRate = j.at("originalSampleRate").get<double>();
    s.durationSeconds = j.at("durationSeconds").get<double>();
    s.waveformCachePath = j.at("waveformCachePath").get<std::string>();
    return s;
}

nlohmann::json derivedToJson(const DerivedSampleDto& d)
{
    return nlohmann::json{
        {"id", d.id},
        {"sourceFileId", d.sourceFileId},
        {"startSample", d.startSample},
        {"endSample", d.endSample},
        {"fadeInSamples", d.fadeInSamples},
        {"fadeOutSamples", d.fadeOutSamples},
        {"normalized", d.normalized},
        {"rootNote", d.rootNote},
        {"bpm", d.bpm},
    };
}

DerivedSampleDto derivedFromJson(const nlohmann::json& j)
{
    DerivedSampleDto d;
    d.id = j.at("id").get<std::string>();
    d.sourceFileId = j.at("sourceFileId").get<std::string>();
    d.startSample = j.at("startSample").get<int64_t>();
    d.endSample = j.at("endSample").get<int64_t>();
    d.fadeInSamples = j.at("fadeInSamples").get<int64_t>();
    d.fadeOutSamples = j.at("fadeOutSamples").get<int64_t>();
    d.normalized = j.at("normalized").get<bool>();
    d.rootNote = j.at("rootNote").get<std::string>();
    d.bpm = j.at("bpm").get<double>();
    return d;
}
} // namespace

std::string serializeSessionDtoToJson(const SessionDto& dto)
{
    nlohmann::json sourceFiles = nlohmann::json::array();
    for (const auto& s : dto.sourceFiles)
    {
        sourceFiles.push_back(sourceToJson(s));
    }

    nlohmann::json kits = nlohmann::json::array();
    for (const auto& k : dto.kits)
    {
        kits.push_back(kitToJson(k));
    }

    nlohmann::json derivedSamples = nlohmann::json::array();
    for (const auto& d : dto.derivedSamples)
    {
        derivedSamples.push_back(derivedToJson(d));
    }

    const nlohmann::json root = nlohmann::json{
        {"schemaVersion", kSchemaVersion},
        {"sessionId", dto.sessionId},
        {"name", dto.name},
        {"createdAtIso8601", dto.createdAtIso8601},
        {"sampleRate", dto.sampleRate},
        {"sourceFiles", std::move(sourceFiles)},
        {"derivedSamples", std::move(derivedSamples)},
        {"kits", std::move(kits)},
    };

    return root.dump(2);
}

std::optional<SessionDto> deserializeSessionDtoFromJson(const std::string& json)
{
    try
    {
        const nlohmann::json root = nlohmann::json::parse(json);
        if (!root.contains("schemaVersion") || root.at("schemaVersion").get<int>() != kSchemaVersion)
        {
            return std::nullopt;
        }

        SessionDto dto;
        dto.sessionId = root.at("sessionId").get<std::string>();
        dto.name = root.at("name").get<std::string>();
        dto.createdAtIso8601 = root.at("createdAtIso8601").get<std::string>();
        dto.sampleRate = root.at("sampleRate").get<double>();

        for (const auto& item : root.at("sourceFiles"))
        {
            dto.sourceFiles.push_back(sourceFromJson(item));
        }
        if (root.contains("derivedSamples"))
        {
            for (const auto& item : root.at("derivedSamples"))
            {
                dto.derivedSamples.push_back(derivedFromJson(item));
            }
        }
        for (const auto& item : root.at("kits"))
        {
            dto.kits.push_back(kitFromJson(item));
        }
        return dto;
    }
    catch (...)
    {
        return std::nullopt;
    }
}
} // namespace padsmith::models
