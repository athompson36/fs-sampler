#pragma once

#include <string_view>

namespace padsmith::core
{
enum class LogLevel
{
    Info,
    Warning,
    Error,
};

// Writes one line to stderr: [PadSmith][LEVEL] message
void log(LogLevel level, std::string_view message);
} // namespace padsmith::core
