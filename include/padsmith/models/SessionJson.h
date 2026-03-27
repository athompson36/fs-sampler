#pragma once

#include <optional>
#include <string>

#include "padsmith/models/SessionDto.h"

namespace padsmith::models
{
// JSON persistence for SessionDto (schema version 1). Waveform peaks are not in DTO; recompute after load if needed.
std::string serializeSessionDtoToJson(const SessionDto& dto);
std::optional<SessionDto> deserializeSessionDtoFromJson(const std::string& json);
} // namespace padsmith::models
