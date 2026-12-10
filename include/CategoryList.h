#ifndef CATEGORYLIST_H
#define CATEGORYLIST_H

#include "Errors.h"


typedef struct CategoryList
{
    int CategoryID;
    char CategoryName[24];
    double MonthlyBudget;
    double MonthlyExpenditure;
    int alert80;
    int alert100;
    struct CategoryList* NEXT;

} CL;

typedef struct CategoryPointer
{
    CL *HEAD;
    int count;
    CL* result;

} CP;
// empty list: CP list = {0};


int strEqualIgnoreCase(const char *a, const char *b);
// 1 if both strings match ignoring upper/lower case, 0 if not

int catFind(CP *l, const char *name);
// l->result = the category with this name

int catFindOrCreate(CP *l, const char *name);
// l->result = the category, added at the end with budget 0 if it is new

int catSetBudget(CP *l, const char *name, double amount);
// finds or creates the category, sets its budget and clears both alerts

int catGetByIndex(CP *l, int i);
// l->result = category number i, counting from 1

int catPrint(const CP *l);
// numbered list: name, spent, budget and % used

int catResetMonth(CP *l);
// new month: spending and both alerts back to 0, budgets kept

int catFree(CP *l);
// frees every category, list back to empty

#endif
