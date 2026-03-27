#include "padsmith/core/AppLog.h"

#include <iostream>

namespace padsmith::core
{
namespace
{
const char* levelTag(LogLevel level)
{
    switch (level)
    {
    case LogLevel::Info:
        return "INFO";
    case LogLevel::Warning:
        return "WARN";
    case LogLevel::Error:
        return "ERROR";
    }
    return "INFO";
}
} // namespace

void log(LogLevel level, std::string_view message)
{
    std::cerr << "[PadSmith][" << levelTag(level) << "] " << message << '\n';
}
} // namespace padsmith::core
