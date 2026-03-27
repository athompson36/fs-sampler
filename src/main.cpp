#include <cstring>
#include <iostream>
#include <string>

#include "padsmith/core/AppIdentity.h"

namespace
{
int printHelp()
{
    std::cout << "PadSmith — macOS pad sampler (CLI stub; GUI Milestone 7+)\n"
              << "Usage:\n"
              << "  padsmith_cli              Print name and version\n"
              << "  padsmith_cli --help|-h    This help\n"
              << "  padsmith_cli --version    Version only\n";
    return 0;
}

int printVersion()
{
    std::cout << padsmith::core::appVersion() << std::endl;
    return 0;
}
} // namespace

int main(int argc, char** argv)
{
    if (argc >= 2)
    {
        const std::string a(argv[1]);
        if (a == "--help" || a == "-h")
        {
            return printHelp();
        }
        if (a == "--version" || a == "-v")
        {
            return printVersion();
        }
        std::cerr << "Unknown argument: " << a << "\n";
        printHelp();
        return 2;
    }

    std::cout << padsmith::core::appName() << " " << padsmith::core::appVersion() << std::endl;
    return 0;
}
