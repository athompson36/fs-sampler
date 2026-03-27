#pragma once

#include <cstddef>
#include <vector>

#include "padsmith/models/SessionModels.h"

namespace padsmith::edit
{
// Stack of session snapshots for undo/redo. Call `notifyWillMutate` with the session
// state immediately before each logical edit; then mutate the session in place.
class SessionUndoRedo
{
public:
    explicit SessionUndoRedo(std::size_t maxDepth = 100);

    void notifyWillMutate(const models::Session& stateBeforeMutation);

    bool undo(models::Session& session);
    bool redo(models::Session& session);

    bool canUndo() const;
    bool canRedo() const;

    void clear();

    std::size_t maxDepth() const;
    void setMaxDepth(std::size_t maxDepth);

private:
    std::vector<models::Session> undo_;
    std::vector<models::Session> redo_;
    std::size_t maxDepth_;
    void trimUndoFromFront();
};
} // namespace padsmith::edit
