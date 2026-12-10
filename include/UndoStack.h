#ifndef UNDOSTACK_H
#define UNDOSTACK_H

#include"ExpenseList.h"     // for EL, the snapshot type
#include"Errors.h"


typedef enum UserAction{

    ACT_ADD,
    ACT_DELETE,
    ACT_EDIT

} ActionType;


typedef struct StackData
{
    ActionType type;
    EL* DATA;                   // the snapshot: a copy for add and edit, the unlinked node for delete
    struct StackData* NEXT;

} USTKD;


typedef struct UndoStack
{
    struct StackData* TOP;
    int count;
    struct StackData* result;

} USTK;


int undoPush(USTK* s , ActionType type, EL* snapshot);
// makes a new node holding type and snapshot, links it above the old TOP, the new node becomes TOP, count goes up by 1
// snapshot: a copy for ACT_ADD and ACT_EDIT, the real unlinked node for ACT_DELETE
// returns SUCCESS, PARAMETER_NOT_FOUND if s or snapshot is NULL, MEM_ALLOCATION_FAIL if malloc fails

int undoPop(USTK* s);
// returns SUCCESS, PARAMETER_NOT_FOUND or STACK_EMPTY; the popped node goes in s->result, nothing is freed

int undoStackEmpty(USTK* s);
// checks if the stack is empty or not

int undoClear(USTK* s);
// It frees each node and its DATA, then resets TOP, count and result

#endif
