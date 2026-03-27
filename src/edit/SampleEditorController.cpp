#include "padsmith/edit/SampleEditorController.h"

namespace padsmith::edit
{
SampleEditorController::SampleEditorController(models::DerivedSample sample, int64_t totalSamples)
    : sample_(std::move(sample))
    , totalSamples_(totalSamples)
{
}

const models::DerivedSample& SampleEditorController::sample() const
{
    return sample_;
}

int64_t SampleEditorController::totalSamples() const
{
    return totalSamples_;
}

void SampleEditorController::notifyWillMutate()
{
    undo_.push_back(sample_);
    redo_.clear();
    trimUndoFromFront();
}

void SampleEditorController::applyTrimFadeRequest(TrimFadeEditRequest request)
{
    applyTrimFadeToDerivedSample(sample_, totalSamples_, request);
}

bool SampleEditorController::undo()
{
    if (undo_.empty())
    {
        return false;
    }
    redo_.push_back(sample_);
    sample_ = undo_.back();
    undo_.pop_back();
    return true;
}

bool SampleEditorController::redo()
{
    if (redo_.empty())
    {
        return false;
    }
    undo_.push_back(sample_);
    sample_ = redo_.back();
    redo_.pop_back();
    return true;
}

bool SampleEditorController::canUndo() const
{
    return !undo_.empty();
}

bool SampleEditorController::canRedo() const
{
    return !redo_.empty();
}

void SampleEditorController::clearUndoHistory()
{
    undo_.clear();
    redo_.clear();
}

std::size_t SampleEditorController::maxUndoDepth() const
{
    return maxUndoDepth_;
}

void SampleEditorController::setMaxUndoDepth(std::size_t maxDepth)
{
    maxUndoDepth_ = maxDepth == 0 ? 1 : maxDepth;
    trimUndoFromFront();
}

void SampleEditorController::trimUndoFromFront()
{
    while (undo_.size() > maxUndoDepth_)
    {
        undo_.erase(undo_.begin());
    }
}
} // namespace padsmith::edit

