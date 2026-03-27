#pragma once

#include <filesystem>
#include <optional>
#include <string>

#include "padsmith/models/SessionModels.h"

namespace padsmith::app
{
struct ExportHistoryEntry
{
    std::string exportId;
    std::string exportName;
    std::string kitId;
    std::string sessionId;
    std::string createdAtUtc;
    std::filesystem::path manifestPath;
    std::filesystem::path exportDirectory;
    int copiedFileCount{0};
};

struct SessionExportResult
{
    std::filesystem::path exportDirectory;
    std::filesystem::path manifestPath;
    std::filesystem::path exportIndexPath;
    int copiedFileCount{0};
};

// Export selected kit: writes manifest.json and copies referenced source files into Samples/.
// Returns nullopt when kit does not exist or write operations fail.
std::optional<SessionExportResult> exportSessionKit(
    const models::Session& session,
    const std::string& kitId,
    const std::string& exportName,
    const std::filesystem::path& exportRoot);

// Read typed export history from <exportRoot>/exports.json.
// Returns empty vector when file is missing or malformed.
std::vector<ExportHistoryEntry> readExportHistory(const std::filesystem::path& exportRoot);
} // namespace padsmith::app
