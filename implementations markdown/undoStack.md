# UndoStack implementation

Files: `include/UndoStack.h` (done) and `src/UndoStack.c` (to write).
Include `<stdlib.h>` in the `.c` for `malloc` and `free`. The header already brings in `ExpenseList.h` and `Errors.h`.

## What it is

A stack built from a linked list. The newest action sits at `TOP`. Push adds a node at the top and pop takes the node off the top. Both are O(1), and there is no size limit, so there is no "full" check.

Real-life picture: a pile of plates. You put a plate on top, you take the top plate off. The plate on top is always the last thing you did.

## The types (already in the header)

| Type | Name | Fields | Meaning |
|---|---|---|---|
| enum | `ActionType` | `ACT_ADD`, `ACT_DELETE`, `ACT_EDIT` | which action the node remembers |
| node | `USTKD` (`struct StackData`) | `type`, `DATA`, `NEXT` | one remembered action. `DATA` is the snapshot (`EL*`). `NEXT` is the older action below it |
| stack | `USTK` (`struct UndoStack`) | `TOP`, `count`, `result` | `TOP` is the newest node, `count` is how many nodes, `result` is the node the last `undoPop` handed back |

Empty stack: `USTK undo = {0};` gives `TOP = NULL`, `count = 0`, `result = NULL`.

## What `DATA` holds (who owns it)

| Action | What the caller pushes as `DATA` | Why |
|---|---|---|
| `ACT_ADD` | a malloc'd copy of the new expense | undo needs the ID to find and remove the real node |
| `ACT_DELETE` | the real node that `listUnlink` took out | undo links that same node back, nothing to rebuild |
| `ACT_EDIT` | a malloc'd copy taken before the edit | undo copies the old values back |

While a node is on the stack, the stack owns its `DATA`. For a copy, set its `NEXT` and `PREV` to NULL, so it never points into the live list.

## Functions

Every function checks `s` first and returns `PARAMETER_NOT_FOUND` if it is NULL. `undoStackEmpty` is the exception, see below.

### 1. undoStackEmpty

Need: `undoPop` and the menu ask "is there anything to undo?"
Returns: 1 or 0, like `isLeapYear`. It is a yes/no answer, not a status. Return 1 if `s` is NULL, so a NULL stack counts as "nothing to undo".
Steps:
Return 1 when `s->TOP` is NULL, otherwise 0.
It only reads, so the parameter can be `const USTK* s`.

### 2. undoPush

Need: called after every add, delete and edit.
Returns: `SUCCESS`, `PARAMETER_NOT_FOUND` if `s` or `snapshot` is NULL, `MEM_ALLOCATION_FAIL` if `malloc` fails.
Steps:
Check `s` and `snapshot`.
malloc one `USTKD`. On failure, return `MEM_ALLOCATION_FAIL`. The caller still owns the snapshot then, so it must free its copy.
Set `type` and `DATA = snapshot`. Push does not copy, it stores the pointer.
Set the node's `NEXT` to the current `s->TOP`, so the new node sits above the old top.
Set `s->TOP` to the new node and add 1 to `count`.
Return `SUCCESS`.

### 3. undoPop

Need: the Undo menu option.
Returns: `SUCCESS`, `PARAMETER_NOT_FOUND`, or `STACK_EMPTY` when there is nothing to undo.
Steps:
Set `s->result = NULL`.
If `undoStackEmpty(s)` is 1, return `STACK_EMPTY`.
Save `s->TOP` in a local pointer.
Move `s->TOP` to that node's `NEXT`.
Set the saved node's `NEXT` to NULL, so it no longer points into the stack.
Subtract 1 from `count`.
Set `s->result` to the saved node and return `SUCCESS`.
Pop frees nothing. The caller reads `s->result->type` and `s->result->DATA`, undoes the action, then frees (see the next section).

Fix needed in the header: the comment under `undoPop` says "returns the snapshot". It returns a status code; the node goes in `s->result`.

### 4. undoClear

Need: frees everything at exit, like `listFree`, `catFree` and `monthFree`.
Returns: `SUCCESS` or `PARAMETER_NOT_FOUND`.
Steps:
Start at `TOP`. For each node: save `NEXT`, free `DATA`, free the node, move to the saved `NEXT`.
Freeing `DATA` is right for all three types. A deleted node on the stack is no longer in the list, so nothing else will free it.
Then set `TOP` and `result` to NULL, and `count` to 0.

## After a pop: undoing each action

This part goes in the Tracker or menu code, not in `UndoStack.c`. Read `node = s->result` right after a `SUCCESS` from `undoPop`.

| `node->type` | Undo steps | Free afterwards |
|---|---|---|
| `ACT_ADD` | `listUnlink` with `node->DATA->ID`, then `monthSubtract` with that expense's date, category and amount | the unlinked real node, `DATA` (the copy), the stack node |
| `ACT_DELETE` | `insertList` with `node->DATA`, then `monthAdd` with its date, category and amount | only the stack node. The list owns `DATA` again |
| `ACT_EDIT` | find the real node with `findById` using `node->DATA->ID`, then `listUnlink` it. `monthSubtract` its current values. Copy amount, category, note and date from `DATA` into it. `insertList` it again, because the date may have changed its place. `monthAdd` the old values | `DATA` (the copy), the stack node |

Real-life picture: the stack node is a sticky note saying "I added expense 7". Undo reads the note, removes expense 7, then throws the note away.

## Watch-outs

- Every add, delete and edit must push. If one change skips the stack, a later undo may look for an ID that has moved or gone.
- If `undoPush` fails after the change was already made, the change stays but cannot be undone. Tell the user, and free the copy.
- Never free `DATA` after undoing a delete, it is back in the list.
- After `undoClear`, the stack is empty and can be reused, the same as `monthFree`.

## Write order

1. `undoStackEmpty`
2. `undoPush`
3. `undoPop`
4. `undoClear`

Then delete `include/stack.h`. Nothing includes it any more.

## Tests (scratchpad, not the project)

| Test | Expect |
|---|---|
| pop on an empty stack | `STACK_EMPTY`, `result` is NULL |
| push 3, pop 3 | comes off newest first, `count` goes 3, 2, 1, 0 |
| pop after the last one | `STACK_EMPTY` |
| NULL `s` or NULL snapshot to push | `PARAMETER_NOT_FOUND` |
| `undoClear` with 3 nodes, then again | both `SUCCESS`, `TOP` NULL, `count` 0 |
| push after `undoClear` | works |
