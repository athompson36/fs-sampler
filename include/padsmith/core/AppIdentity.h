#pragma once

#include <string>

namespace padsmith::core
{
std::string appName();

// Semantic version string (from CMake PROJECT_VERSION when built via CMake).
std::string appVersion();
}
