#include "padsmith/core/AppIdentity.h"

#ifndef PADSMITH_VERSION_STRING
#define PADSMITH_VERSION_STRING "0.1.0"
#endif

namespace padsmith::core
{
std::string appName()
{
    return "PadSmith";
}

std::string appVersion()
{
    return PADSMITH_VERSION_STRING;
}
}
