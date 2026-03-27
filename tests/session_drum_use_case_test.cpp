#include "padsmith/app/SessionDrumUseCase.h"
#include "padsmith/edit/SessionUndoRedo.h"

int main()
{
    using namespace padsmith::app;
    using namespace padsmith::edit;
    using namespace padsmith::models;
    using namespace padsmith::dsp;

    Session session = makeDefaultSession("sess-1", "Session", 44100.0);
    session.derivedSamples.push_back(DerivedSample{
        .id = "derived-1",
        .sourceFileId = "src-existing",
    });

    Kit builtKit = makeDefaultKit("tmp", "tmp");
    builtKit.pads[0].sampleId = "derived-1";
    builtKit.pads[1].sampleId = "derived-2";
    builtKit.pads[0].label = "kick";
    builtKit.pads[1].label = "snare";

    DrumKitPipelineBuildResult build;
    build.kit = builtKit;
    build.derivedSamples = {
        DerivedSample{.id = "derived-1", .sourceFileId = "src-a"},
        DerivedSample{.id = "derived-2", .sourceFileId = "src-b"},
    };
    build.assignments = {
        DrumPadAssignment{.sampleId = "sample-a", .label = DrumLabel::Kick, .padIndex = 0},
        DrumPadAssignment{.sampleId = "sample-b", .label = DrumLabel::Snare, .padIndex = 1},
    };

    SessionDrumUseCase useCase(session);
    const auto applied = useCase.applyDrumBuild(build, "kit-01", "My Kit");

    if (applied.kitIndex != 0 || applied.assignedPadCount != 2 || applied.addedDerivedSampleCount != 2)
    {
        return 1;
    }
    if (session.kits.size() != 1 || session.kits[0].id != "kit-01")
    {
        return 1;
    }
    if (session.derivedSamples.size() != 3)
    {
        return 1;
    }

    // Rebasing avoids collisions with existing derived-1.
    if (session.kits[0].pads[0].sampleId != "derived-2" || session.kits[0].pads[1].sampleId != "derived-3")
    {
        return 1;
    }

    // Apply again with same kit id => update existing kit index, append more derived samples.
    const auto applied2 = useCase.applyDrumBuild(build, "kit-01", "My Kit Updated");
    if (applied2.kitIndex != 0)
    {
        return 1;
    }
    if (session.kits.size() != 1 || session.kits[0].name != "My Kit Updated")
    {
        return 1;
    }
    if (session.derivedSamples.size() != 5)
    {
        return 1;
    }

    Session session2 = makeDefaultSession("sess-2", "Session2", 44100.0);
    SessionUndoRedo ur;
    int preMutate = 0;
    SessionDrumUseCase useCase2(
        session2,
        [&]() {
            ur.notifyWillMutate(session2);
            ++preMutate;
        });
    const auto r = useCase2.applyDrumBuild(build, "kit-x", "K");
    if (preMutate != 1 || r.kitIndex != 0)
    {
        return 1;
    }
    if (!ur.canUndo() || !ur.undo(session2))
    {
        return 1;
    }
    if (!session2.kits.empty() || !session2.derivedSamples.empty())
    {
        return 1;
    }

    return 0;
}
