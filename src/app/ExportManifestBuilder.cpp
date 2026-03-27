#include "padsmith/app/ExportManifestBuilder.h"

#include <nlohmann/json.hpp>

namespace padsmith::app
{
std::optional<std::string> buildExportManifestJson(
    const models::Session& session,
    const std::string& kitId,
    const std::string& exportName)
{
    const models::Kit* kitPtr = nullptr;
    for (const auto& k : session.kits)
    {
        if (k.id == kitId)
        {
            kitPtr = &k;
            break;
        }
    }
    if (kitPtr == nullptr)
    {
        return std::nullopt;
    }

    nlohmann::json pads = nlohmann::json::array();
    for (const auto& pad : kitPtr->pads)
    {
        std::string sourceFileId;
        std::string sourcePath;

        if (!pad.sampleId.empty())
        {
            for (const auto& ds : session.derivedSamples)
            {
                if (ds.id == pad.sampleId)
                {
                    sourceFileId = ds.sourceFileId;
                    break;
                }
            }
            if (!sourceFileId.empty())
            {
                for (const auto& sf : session.sourceFiles)
                {
                    if (sf.id == sourceFileId)
                    {
                        sourcePath = sf.path;
                        break;
                    }
                }
            }
        }

        pads.push_back(nlohmann::json{
            {"padIndex", pad.index},
            {"padLabel", pad.label},
            {"derivedSampleId", pad.sampleId},
            {"sourceFileId", sourceFileId},
            {"sourcePath", sourcePath},
        });
    }

    const nlohmann::json root = nlohmann::json{
        {"schemaVersion", 1},
        {"exportName", exportName},
        {"sessionId", session.sessionId},
        {"kit", nlohmann::json{
            {"id", kitPtr->id},
            {"name", kitPtr->name},
            {"pads", std::move(pads)},
        }},
    };

    return root.dump(2);
}
} // namespace padsmith::app
