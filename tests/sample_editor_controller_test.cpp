#include <cmath>

#include "padsmith/edit/SampleEditorController.h"

int main()
{
    using namespace padsmith::edit;
    using namespace padsmith::models;

    DerivedSample sample;
    SampleEditorController controller(sample, 100);

    TrimFadeEditRequest req{
        .requestedTrim = TrimRegion{.startSample = 10, .endSample = 5},
        .requestedFadeInSamples = 20,
        .requestedFadeOutSamples = 20,
    };

    controller.applyTrimFadeRequest(req);

    const auto& updated = controller.sample();
    if (updated.startSample != 10 || updated.endSample != 11)
    {
        return 1;
    }
    if (updated.fadeInSamples + updated.fadeOutSamples != 1)
    {
        return 1;
    }

    // Total samples <= 0 => degenerate region and no fades.
    SampleEditorController controller2(sample, 0);
    controller2.applyTrimFadeRequest(req);
    const auto& updated2 = controller2.sample();
    if (updated2.startSample != 0 || updated2.endSample != 0)
    {
        return 1;
    }
    if (updated2.fadeInSamples != 0 || updated2.fadeOutSamples != 0)
    {
        return 1;
    }

    // Undo/redo around trim/fade apply
    DerivedSample base;
    base.id = "ds-1";
    base.sourceFileId = "src-1";
    SampleEditorController ctrl(base, 100);
    TrimFadeEditRequest reqOk{
        .requestedTrim = TrimRegion{.startSample = 5, .endSample = 90},
        .requestedFadeInSamples = 2,
        .requestedFadeOutSamples = 3,
    };
    ctrl.notifyWillMutate();
    ctrl.applyTrimFadeRequest(reqOk);
    const auto afterEdit = ctrl.sample();
    if (!ctrl.canUndo() || ctrl.canRedo())
    {
        return 1;
    }
    if (!ctrl.undo())
    {
        return 1;
    }
    const auto& restored = ctrl.sample();
    if (restored.startSample != base.startSample || restored.endSample != base.endSample)
    {
        return 1;
    }
    if (!ctrl.canRedo())
    {
        return 1;
    }
    if (!ctrl.redo())
    {
        return 1;
    }
    const auto& again = ctrl.sample();
    if (again.startSample != afterEdit.startSample || again.endSample != afterEdit.endSample)
    {
        return 1;
    }
    ctrl.notifyWillMutate();
    TrimFadeEditRequest reqSmall{
        .requestedTrim = TrimRegion{.startSample = 10, .endSample = 20},
        .requestedFadeInSamples = 0,
        .requestedFadeOutSamples = 0,
    };
    ctrl.applyTrimFadeRequest(reqSmall);
    if (ctrl.canRedo())
    {
        return 1;
    }
    return 0;
}


