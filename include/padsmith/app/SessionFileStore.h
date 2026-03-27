#pragma once

#include <filesystem>
#include <optional>

#include "padsmith/models/SessionDto.h"

namespace padsmith::app
{
// Writes session JSON atomically: temp file next to destination, then rename.
// On success, removes any sibling autosave file (crash-recovery artifact).
bool saveSessionDtoAtomic(const std::filesystem::path& path, const models::SessionDto& dto);

// Reads session JSON from disk. Returns nullopt on missing file, parse error, or I/O error.
std::optional<models::SessionDto> loadSessionDtoAtomic(const std::filesystem::path& path);

// Sidecar path used for autosave / recovery: `<main>.autosave` (e.g. session.json.autosave).
std::filesystem::path sessionAutosavePath(const std::filesystem::path& mainSessionPath);

// Atomic write of DTO to the autosave sidecar (Milestone 7: periodic safety net).
bool saveSessionAutosaveAtomic(const std::filesystem::path& mainSessionPath, const models::SessionDto& dto);

// Removes autosave sidecar if present (no error if missing).
bool clearSessionAutosave(const std::filesystem::path& mainSessionPath);

// Loads main session if valid; if main is missing or corrupt JSON, tries autosave sidecar.
std::optional<models::SessionDto> loadSessionWithRecovery(const std::filesystem::path& mainSessionPath);
} // namespace padsmith::app
