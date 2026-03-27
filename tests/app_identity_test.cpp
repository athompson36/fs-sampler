#include <string>

#include "padsmith/core/AppIdentity.h"

int main()
{
    const std::string name = padsmith::core::appName();
    if (name != "PadSmith")
    {
        return 1;
    }
    const std::string ver = padsmith::core::appVersion();
    if (ver.empty())
    {
        return 1;
    }
    return 0;
}
