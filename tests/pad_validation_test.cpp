#include "padsmith/models/SessionModels.h"

int main()
{
    using namespace padsmith::models;

    Kit kit = makeDefaultKit("kit-validate", "Validate");
    if (!validateKitPads(kit))
    {
        return 1;
    }

    if (isValidPadIndex(-1) || !isValidPadIndex(0) || !isValidPadIndex(15) || isValidPadIndex(16))
    {
        return 1;
    }

    const bool replaced = tryReplacePadSample(kit, 3, "sample-003");
    if (!replaced || kit.pads.at(3).sampleId != "sample-003")
    {
        return 1;
    }

    if (tryReplacePadSample(kit, 16, "bad-sample"))
    {
        return 1;
    }

    kit.pads.at(5).index = 4;
    if (validateKitPads(kit))
    {
        return 1;
    }

    return 0;
}
