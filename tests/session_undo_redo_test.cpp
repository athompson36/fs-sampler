#include "padsmith/edit/SessionUndoRedo.h"
#include "padsmith/models/SessionModels.h"

int main()
{
    using namespace padsmith::edit;
    using namespace padsmith::models;

    Session s = makeDefaultSession("u1", "Original", 44100.0);
    SessionUndoRedo stack(3);

    stack.notifyWillMutate(s);
    s.name = "FirstEdit";
    if (!stack.canUndo())
    {
        return 1;
    }
    if (!stack.undo(s) || s.name != "Original")
    {
        return 1;
    }
    if (!stack.canRedo() || stack.canUndo())
    {
        return 1;
    }
    if (!stack.redo(s) || s.name != "FirstEdit")
    {
        return 1;
    }

    stack.notifyWillMutate(s);
    s.name = "SecondEdit";
    if (stack.canRedo())
    {
        return 1;
    }
    if (!stack.undo(s) || s.name != "FirstEdit")
    {
        return 1;
    }

    // Max depth 2: oldest checkpoint is dropped when a third edit is prepared
    SessionUndoRedo small(2);
    Session a = makeDefaultSession("d", "A", 44100.0);
    small.notifyWillMutate(a);
    a.name = "B";
    small.notifyWillMutate(a);
    a.name = "C";
    small.notifyWillMutate(a);
    a.name = "D";
    if (!small.undo(a) || a.name != "C")
    {
        return 1;
    }
    if (!small.undo(a) || a.name != "B")
    {
        return 1;
    }
    if (small.undo(a))
    {
        return 1;
    }

    return 0;
}
