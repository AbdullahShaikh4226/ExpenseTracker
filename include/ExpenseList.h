#ifndef EXPENSELIST_H
#define EXPENSELIST_H
#include "Errors.h"
#include "Date.h"

typedef struct ExpenseList
{
    // main node
    /*
        date, main expense, CATEGORIES, DLL with head tail, int position number or ID
    */
    int ID;
    double amount; 
    struct ExpenseList *NEXT;
    struct ExpenseList *PREV;
    char category[24];
    char note[64];
    Date date;
    int Position;

} ExpenseList, EL;

typedef struct ExpensePointer
{
    EL *HEAD;
    EL *TAIL;
    int count;
    int nextId;     // ID for the next new node, start it at 1
    int nextPosition;
    EL *result;     // node from the last createNode, listUnlink or findById, NULL if it failed
} EP;
// empty list: EP list = {NULL, NULL, 0, 1};


// every function below returns SUCCESS or an error code
// createNode, listUnlink and findById put their node in l->result: read it right after the call, the next call replaces it

int createNode(EP *l, double amount, const char *category, const char *note, Date date);
// makes one new node with the given values, not linked yet, l->result = the new node

int insertList(EP *l, EL *n);
    /*
    adds node n to the list, sorted by date: oldest at HEAD, newest at TAIL
    */

int listUnlink(EP *e, int ID);
// takes one node out without freeing it, e->result = that node

int findById(EP *l, int id);
// l->result = the node with this ID

int findPosition(const EP *l, int id, int *out);
// *out = the node's place in the list (1 = HEAD)

int printForward(const EP *e);
// print the list on terminal 

int printBackward(const EP *e);

int filterCategory(const EP *e, const char *category);
// prints one category's expenses, walks HEAD to TAIL and compares each node's category with the name

int filterRange(const EP *e, Date start, Date end);    // CHANGED: returns int for error codes, const because it only reads
// CHANGED: prints expenses from start to end, both dates included, stops once a date is past end

int filterAmount(const EP *e, double min, double max);

int searchNote(const EP *e, const char *word);
// Prints expenses whose note contains a word.

int listFree(EP *e);    // CHANGED: returns int, takes the list, not const because it changes it
// CHANGED: frees every node from HEAD, saving NEXT before each free, then sets the list back to empty

#endif
