#include <unordered_map>
#include <vector>

#include "padsmith/app/DrumKitBuilder.h"

int main()
{
    using namespace padsmith::app;
    using namespace padsmith::dsp;
    using namespace padsmith::models;

    Kit kit = makeDefaultKit("kit-1", "Kit");
    std::vector<DrumPadAssignment> assignments{
        DrumPadAssignment{.sampleId = "sample-a", .label = DrumLabel::Kick, .padIndex = 0},
        DrumPadAssignment{.sampleId = "sample-b", .label = DrumLabel::Snare, .padIndex = 1},
        DrumPadAssignment{.sampleId = "missing", .label = DrumLabel::ClosedHat, .padIndex = 2},
        DrumPadAssignment{.sampleId = "sample-c", .label = DrumLabel::Fx, .padIndex = 30},
    };

    std::unordered_map<std::string, std::string> sourceBySample{
        {"sample-a", "src-a"},
        {"sample-b", "src-b"},
        {"sample-c", "src-c"},
    };

    const auto result = applyDrumAssignmentsToKit(kit, assignments, sourceBySample);
    if (result.assignedPadCount != 2)
    {
        return 1;
    }
    if (result.derivedSamples.size() != 2)
    {
        return 1;
    }
    if (result.derivedSamples[0].sourceFileId != "src-a" || result.derivedSamples[1].sourceFileId != "src-b")
    {
        return 1;
    }

    if (kit.pads[0].sampleId.empty() || kit.pads[1].sampleId.empty())
    {
        return 1;
    }
    if (kit.pads[0].label != "kick" || kit.pads[1].label != "snare")
    {
        return 1;
    }

    return 0;
}
