#include "padsmith/edit/SessionUndoRedo.h"

namespace padsmith::edit
{
SessionUndoRedo::SessionUndoRedo(std::size_t maxDepth)
    : maxDepth_(maxDepth == 0 ? 1 : maxDepth)
{
}

void SessionUndoRedo::notifyWillMutate(const models::Session& stateBeforeMutation)
{
    undo_.push_back(stateBeforeMutation);
    redo_.clear();
    trimUndoFromFront();
}

bool SessionUndoRedo::undo(models::Session& session)
{
    if (undo_.empty())
    {
        return false;
    }
    redo_.push_back(session);
    session = undo_.back();
    undo_.pop_back();
    return true;
}

bool SessionUndoRedo::redo(models::Session& session)
{
    if (redo_.empty())
    {
        return false;
    }
    undo_.push_back(session);
    session = redo_.back();
    redo_.pop_back();
    return true;
}

bool SessionUndoRedo::canUndo() const
{
    return !undo_.empty();
}

bool SessionUndoRedo::canRedo() const
{
    return !redo_.empty();
}

void SessionUndoRedo::clear()
{
    undo_.clear();
    redo_.clear();
}

std::size_t SessionUndoRedo::maxDepth() const
{
    return maxDepth_;
}

void SessionUndoRedo::setMaxDepth(std::size_t maxDepth)
{
    maxDepth_ = maxDepth == 0 ? 1 : maxDepth;
    trimUndoFromFront();
}

void SessionUndoRedo::trimUndoFromFront()
{
    while (undo_.size() > maxDepth_)
    {
        undo_.erase(undo_.begin());
    }
}
} // namespace padsmith::edit
