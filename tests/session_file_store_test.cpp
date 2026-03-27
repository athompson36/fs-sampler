#include <filesystem>
#include <fstream>
#include <string>

#include "padsmith/app/SessionFileStore.h"
#include "padsmith/models/SessionDto.h"
#include "padsmith/models/SessionModels.h"

int main()
{
    using namespace padsmith::app;
    using namespace padsmith::models;

    const std::filesystem::path base =
        std::filesystem::temp_directory_path() / "padsmith_session_store_test";
    std::error_code ec;
    std::filesystem::remove_all(base, ec);
    std::filesystem::create_directories(base, ec);
    if (ec)
    {
        return 1;
    }

    const std::filesystem::path sessionPath = base / "session.json";

    Session session = makeDefaultSession("file-1", "File Test", 44100.0);
    session.createdAtIso8601 = "2026-03-26T00:00:00Z";
    session.sourceFiles.push_back(SourceAudioFile{
        .id = "s1",
        .path = "/tmp/x.wav",
        .channelMode = ChannelMode::Mono,
        .originalSampleRate = 44100.0,
        .durationSeconds = 1.0,
        .waveformCachePath = "",
    });

    const SessionDto dto = toDto(session);
    if (!saveSessionDtoAtomic(sessionPath, dto))
    {
        return 1;
    }
    if (!std::filesystem::exists(sessionPath))
    {
        return 1;
    }
    const auto loaded = loadSessionDtoAtomic(sessionPath);
    if (!loaded.has_value())
    {
        return 1;
    }
    const Session roundTrip = fromDto(loaded.value());
    if (roundTrip.sessionId != "file-1" || roundTrip.sourceFiles.size() != 1)
    {
        return 1;
    }
    if (roundTrip.sourceFiles.front().path != "/tmp/x.wav")
    {
        return 1;
    }

    // Milestone 7: autosave + recovery
    Session sessionB = makeDefaultSession("recover-1", "Recover", 48000.0);
    const SessionDto dtoB = toDto(sessionB);
    if (!saveSessionAutosaveAtomic(sessionPath, dtoB))
    {
        return 1;
    }
    const auto autoPath = sessionAutosavePath(sessionPath);
    if (!std::filesystem::is_regular_file(autoPath))
    {
        return 1;
    }
    {
        const auto recovered = loadSessionWithRecovery(sessionPath);
        if (!recovered.has_value())
        {
            return 1;
        }
        const Session s = fromDto(recovered.value());
        if (s.sessionId != "file-1")
        {
            return 1;
        }
    }
    std::filesystem::remove(sessionPath);
    {
        const auto recoveredOnlyAutosave = loadSessionWithRecovery(sessionPath);
        if (!recoveredOnlyAutosave.has_value())
        {
            return 1;
        }
        if (fromDto(recoveredOnlyAutosave.value()).sessionId != "recover-1")
        {
            return 1;
        }
    }
    {
        std::ofstream corrupt(sessionPath, std::ios::binary | std::ios::trunc);
        corrupt << "{ not json";
    }
    {
        const auto recoveredCorrupt = loadSessionWithRecovery(sessionPath);
        if (!recoveredCorrupt.has_value() || fromDto(recoveredCorrupt.value()).sessionId != "recover-1")
        {
            return 1;
        }
    }
    {
        const SessionDto dtoMain = toDto(makeDefaultSession("main-ok", "Main", 44100.0));
        if (!saveSessionDtoAtomic(sessionPath, dtoMain))
        {
            return 1;
        }
        if (std::filesystem::is_regular_file(autoPath))
        {
            return 1;
        }
        const auto loadedMain = loadSessionWithRecovery(sessionPath);
        if (!loadedMain.has_value() || fromDto(loadedMain.value()).sessionId != "main-ok")
        {
            return 1;
        }
    }

    std::filesystem::remove_all(base, ec);
    return 0;
}
