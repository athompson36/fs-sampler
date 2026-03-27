#include "padsmith/models/SessionModels.h"

int main()
{
    using namespace padsmith::models;

    Kit kit = makeDefaultKit("kit-01", "Default Kit");
    if (kit.pads.size() != 16)
    {
        return 1;
    }
    if (kit.pads.front().index != 0 || kit.pads.back().index != 15)
    {
        return 1;
    }

    Session session = makeDefaultSession("session-01", "Scratch Session", 48000.0);
    if (session.sampleRate != 48000.0)
    {
        return 1;
    }
    if (!session.kits.empty())
    {
        return 1;
    }
    return 0;
}
