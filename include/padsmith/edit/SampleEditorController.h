#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "padsmith/edit/DerivedSampleEditor.h"

namespace padsmith::edit
{
// Thin controller that owns a DerivedSample and applies trim/fade edit requests
// using the pure math + editor functions.
class SampleEditorController
{
public:
    SampleEditorController(models::DerivedSample sample, int64_t totalSamples);

    const models::DerivedSample& sample() const;
    int64_t totalSamples() const;

    // Call before `applyTrimFadeRequest` to record the current sample for undo.
    void notifyWillMutate();

    void applyTrimFadeRequest(TrimFadeEditRequest request);

    bool undo();
    bool redo();
    bool canUndo() const;
    bool canRedo() const;

    void clearUndoHistory();

    std::size_t maxUndoDepth() const;
    void setMaxUndoDepth(std::size_t maxDepth);

private:
    models::DerivedSample sample_;
    int64_t totalSamples_{0};
    std::vector<models::DerivedSample> undo_;
    std::vector<models::DerivedSample> redo_;
    std::size_t maxUndoDepth_{100};
    void trimUndoFromFront();
};
} // namespace padsmith::edit

