#include<stdio.h>
#include"UndoStack.h"
// #include"ExpenseList.h"  INCLUDED VIA UNDOSTACK.h crazyy shiii
#include<stdlib.h>

int undoStackEmpty(USTK* s){

    if(s == NULL)
        return 1;
    
    if(s->count == 0 || s->TOP == NULL)
        return 1;
    
    return 0;
}


int undoPush(USTK* s , ActionType type, EL* snapshot){

    if(s == NULL || snapshot == NULL)
        return PARAMETER_NOT_FOUND;

    USTKD* undoNode = (USTKD*)malloc(sizeof(USTKD));
    
    if(undoNode == NULL)
        return MEM_ALLOCATION_FAIL;

    undoNode->type = type;
    undoNode->DATA = snapshot;

    undoNode->NEXT = s->TOP;
    s->TOP = undoNode;
    s->count++;

    return SUCCESS;
}


int undoPop(USTK* s){

    if(s == NULL)
        return PARAMETER_NOT_FOUND;

    s->result = NULL;

    if(undoStackEmpty(s))
        return STACK_EMPTY;

    USTKD* temp;

    temp = s->TOP;

    s->TOP = temp->NEXT;
    temp->NEXT = NULL;
    s->count--;

    s->result = temp;

    return SUCCESS;

}


int undoClear(USTK* s){

    if(s == NULL)
        return PARAMETER_NOT_FOUND;

    USTKD* temp;
    temp = s->TOP;
    while(temp != NULL){

        USTKD* nextNode = temp->NEXT;   // CHANGED: save NEXT first, temp->NEXT can't be read after free(temp)
        free(temp->DATA);
        free(temp);                     // CHANGED: the node itself was never freed
        temp = nextNode;

    }
    s->TOP = NULL;
    s->result = NULL;
    s->count = 0;

    return SUCCESS;
}