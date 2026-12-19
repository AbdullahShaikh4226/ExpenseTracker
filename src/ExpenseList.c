#include "ExpenseList.h"
#include<stdlib.h>
#include<stdio.h>
#include<string.h>
#include"Date.h"
#include "Errors.h"


int createNode(EP *l, double amount, const char *category, const char *note, Date date){

    // makes one new node with the given values, not linked to anything yet
    // l->result = the new node

    if(l == NULL){
        return PARAMETER_NOT_FOUND;
    }

    l->result = NULL;                   // so a failed call never leaves an old node here

    if(category == NULL || note == NULL){
        return PARAMETER_NOT_FOUND;
    }

    EL *newnode = (EL*)malloc(sizeof(EL));
    if(newnode == NULL){
        return MEM_ALLOCATION_FAIL;
    }

    newnode->Position = l->nextPosition++;
    newnode->ID = l->nextId++;          // every node gets the next free number: 1, 2, 3 ...
    newnode->amount = amount;
    snprintf(newnode->category, sizeof newnode->category, "%s", category);   // copies text, cuts it if too long
    snprintf(newnode->note, sizeof newnode->note, "%s", note);
    newnode->date = date;
    newnode->NEXT = NULL;
    newnode->PREV = NULL;

    l->result = newnode;
    return SUCCESS;
}


int insertList(EP *l, EL *n){

    // adds node n to the list, keeping it sorted by date (oldest at HEAD, newest at TAIL)

    if(l == NULL || n == NULL){
        return PARAMETER_NOT_FOUND;
    }

    // case 1: first ever node, it is both HEAD and TAIL
    if(l->HEAD == NULL){
        l->HEAD = n;
        l->TAIL = n;
        l->count++;
        return SUCCESS;
    }

    // case 2: same date or newer than TAIL, add at the end (the usual case)
    if(dateKey(n->date) >= dateKey(l->TAIL->date)){
        n->PREV = l->TAIL;
        l->TAIL->NEXT = n;
        l->TAIL = n;
        l->count++;
        return SUCCESS;
    }

    // case 3: older date, walk from HEAD to the first node with a later date and put n before it
    EL *temp = l->HEAD;
    while(dateKey(temp->date) <= dateKey(n->date)){
        temp = temp->NEXT;              // cannot run past TAIL: n is older than TAIL
    }

    n->NEXT = temp;
    n->PREV = temp->PREV;
    if(temp->PREV != NULL)
        temp->PREV->NEXT = n;
    else
        l->HEAD = n;                    // n is older than every node, so it becomes the new HEAD
    temp->PREV = n;
    l->count++;
    return SUCCESS;
}


int listUnlink(EP *e, int ID){

    if(e == NULL)
        return PARAMETER_NOT_FOUND;
    /*
        To delete a node 
        features - delete any node in between, all node still stay connected
                   delete any node at end or start
    */

    /*  ARTIFACT DEFINITION
        Takes one node out and returns it without freeing it,
        so undo can put it back. Fixes HEAD, TAIL and count
    */

    int status = findById(e, ID);       // sets e->result, which stays set for the caller

    if(status != SUCCESS)
        return status;

    EL* temp = e->result;

    if(temp->PREV != NULL)
        temp->PREV->NEXT = temp->NEXT;
    else
        e->HEAD = temp->NEXT;

    if(temp->NEXT != NULL)
        temp->NEXT->PREV = temp->PREV;
    else
        e->TAIL = temp->PREV;

    temp->PREV = NULL;
    temp->NEXT = NULL;
    e->count--;

    return SUCCESS;

/*    temp->PREV->NEXT = temp->NEXT;
    if(temp->NEXT != NULL)
        temp->NEXT->PREV = temp->PREV;
*/
    // not freeing the memory yet for UNDO STACK IMPLEMENTATION

}


int findById(EP *l, int id){

    // walks from HEAD, l->result = the matching node

    if(l == NULL)
        return PARAMETER_NOT_FOUND;

    l->result = NULL;                   // so a failed call never leaves an old node here

    for(EL *temp = l->HEAD; temp != NULL; temp = temp->NEXT){
        if(temp->ID == id){
            l->result = temp;
            return SUCCESS;
        }
    }
    return ID_NOT_FOUND;
}


int findPosition(const EP *l, int id, int *out){

    // position is counted during the walk, so deletes can never disturb it

    if(l == NULL || out == NULL)
        return PARAMETER_NOT_FOUND;

    int pos = 1;
    for(EL *temp = l->HEAD; temp != NULL; temp = temp->NEXT){
        if(temp->ID == id){
            *out = pos;
            return SUCCESS;
        }
        pos++;
    }
    return ID_NOT_FOUND;
}


int printForward(const EP *e){
    // method- take header node and print the list left to right. O(n)

    if(e == NULL)
        return PARAMETER_NOT_FOUND;

    EL *temp;
    temp = e->HEAD;

    printf("HEADER <=> ");

    while(temp != NULL){
        printf("%.2f <=> ", temp->amount);
        temp = temp->NEXT;
    }

    printf("NULL\n");

    return SUCCESS;
}


int printBackward(const EP *e){

    if(e == NULL)
        return PARAMETER_NOT_FOUND;

    EL* temp;
    temp = e->TAIL;

    printf("TAIL <=> ");

    while(temp != NULL){
        printf("%.2f <=> ", temp->amount);
        temp = temp->PREV;
    }

    printf("NULL\n");

    return SUCCESS;
}

int filterCategory(const EP *e, const char *category){
    /*  ARTIFACT DEFINITION
        Print one category's expenses, ignoring upper/lower case
        full walk from HEAD. O(n)
    */

    if(e == NULL || category == NULL)
        return PARAMETER_NOT_FOUND;

    EL* temp;
    temp = e->HEAD;

    printf("CATEGORY - %s \n", category);

    while(temp != NULL){
        // shortcut: strcmp is case-sensitive, swap for strEqualIgnoreCase once CategoryList.c has it
        if(strcmp(temp->category, category) == 0){
            printf("| ID - %d | AMOUNT - %.2f | \n", temp->ID, temp->amount);
        }
        temp = temp->NEXT;

    }
    printf(" **END OF CATEGORY** \n");
    return SUCCESS;
}


int filterRange(const EP *e, Date start, Date end){    // CHANGED: int so it can return error codes, const because it only reads
    /*
        ARTIFACT DEFINITION
        Print expenses between two dates, both included.
        Stop as soon as a date is past end
    */

        if(e == NULL)
        return PARAMETER_NOT_FOUND;

    EL* temp;
    temp = e->HEAD;

    int startKey = dateKey(start);      // CHANGED: structs cannot use == or <, so compare date keys
    int endKey = dateKey(end);

    while(temp != NULL){
        int tempKey = dateKey(temp->date);

        if(tempKey > endKey)            // CHANGED: list is sorted, nothing later can match
            break;

        if(tempKey >= startKey){
            printf("| DATE - %d/%d/%d | ID - %d | AMOUNT - %.2f | \n", temp->date.d, temp->date.m, temp->date.y ,  temp->ID, temp->amount);
        }

        temp = temp->NEXT;              // CHANGED: moves on every pass, so the loop always ends
    }

    return SUCCESS;
}


int filterAmount(const EP *e, double min, double max){
    
    if(e == NULL)
        return PARAMETER_NOT_FOUND;

    EL* temp;
    temp = e->HEAD;

    while(temp != NULL){
        if(temp->amount >= min && temp->amount <= max){
            printf("| DATE - %d/%d/%d | ID - %d | AMOUNT - %.2f | \n", temp->date.d, temp->date.m, temp->date.y ,  temp->ID, temp->amount);           
        }

        temp = temp->NEXT;
    }   
    
    return SUCCESS;
}


int searchNote(const EP *e, const char *word){

    /*
        ARTIFACT DEFINITION
        Print expenses whose note contains the word,
        on lower-cased copies, using strstr
    */

    if(e == NULL || word == NULL)       // CHANGED: strstr crashes on NULL
        return PARAMETER_NOT_FOUND;

    EL* temp;
    temp = e->HEAD;

    while(temp != NULL){
        // shortcut: strstr is case-sensitive, swap for lower-cased copies once CategoryList.c has its helper
        if(strstr(temp->note, word)){
            printf("| DATE - %d/%d/%d | ID - %d | AMOUNT - %.2f | NOTE - %s | \n", temp->date.d, temp->date.m, temp->date.y ,  temp->ID, temp->amount, temp->note);
        }

        temp = temp->NEXT;
    }

    return SUCCESS;
}


int listFree(EP *e){

    /*
        ARTIFACT DEFINITION
        Free every node from HEAD, then set the list back to empty
    */

    if(e == NULL)
        return PARAMETER_NOT_FOUND;

    EL* temp;
    temp = e->HEAD;

    while(temp != NULL){
        EL* next = temp->NEXT;          // save it first, temp is gone after free
        free(temp);
        temp = next;
    }

    e->HEAD = NULL;
    e->TAIL = NULL;
    e->count = 0;
    e->result = NULL;                   // it may point at a freed node

    return SUCCESS;
}
