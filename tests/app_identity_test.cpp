#include <string>

#include "padsmith/core/AppIdentity.h"

int main()
{
    const std::string name = padsmith::core::appName();
    if (name != "PadSmith starter scaffold")
    {
        return 1;
    }
    return 0;
}
