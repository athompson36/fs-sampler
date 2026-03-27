#include <string>

#include "padsmith/app/ExportManifestBuilder.h"
#include "padsmith/models/SessionModels.h"

int main()
{
    using namespace padsmith::app;
    using namespace padsmith::models;

    Session session = makeDefaultSession("sess-x", "Session", 44100.0);
    session.sourceFiles.push_back(SourceAudioFile{
        .id = "src-a",
        .path = "/tmp/source-a.wav",
    });
    session.derivedSamples.push_back(DerivedSample{
        .id = "derived-a",
        .sourceFileId = "src-a",
    });

    Kit kit = makeDefaultKit("kit-a", "Kit A");
    kit.pads[0].label = "kick";
    kit.pads[0].sampleId = "derived-a";
    session.kits.push_back(kit);

    const auto missing = buildExportManifestJson(session, "kit-missing", "Export 1");
    if (missing.has_value())
    {
        return 1;
    }

    const auto json = buildExportManifestJson(session, "kit-a", "Export 1");
    if (!json.has_value() || json->empty())
    {
        return 1;
    }

    // Deterministic key presence checks.
    if (json->find("\"exportName\": \"Export 1\"") == std::string::npos)
    {
        return 1;
    }
    if (json->find("\"sessionId\": \"sess-x\"") == std::string::npos)
    {
        return 1;
    }
    if (json->find("\"derivedSampleId\": \"derived-a\"") == std::string::npos)
    {
        return 1;
    }
    if (json->find("\"sourcePath\": \"/tmp/source-a.wav\"") == std::string::npos)
    {
        return 1;
    }

    return 0;
}
