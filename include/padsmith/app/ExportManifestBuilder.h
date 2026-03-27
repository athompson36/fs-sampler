#pragma once

#include <optional>
#include <string>

#include "padsmith/models/SessionModels.h"

namespace padsmith::app
{
// Build deterministic export metadata JSON for a kit in session.
// Returns nullopt if kit is missing.
std::optional<std::string> buildExportManifestJson(
    const models::Session& session,
    const std::string& kitId,
    const std::string& exportName);
} // namespace padsmith::app
