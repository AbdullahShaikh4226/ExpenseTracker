#ifndef MONTHLIST_H
#define MONTHLIST_H

#include "Errors.h"
#include "Date.h"

typedef struct MonthCategory
{
    char CategoryName[24];
    double CategoryExpense;
    struct MonthCategory* NEXT;

} MC;

typedef struct MonthList
{
    int m, y;
    double MonthExpense;
    MC* cats;
    struct MonthList* NEXT;

} ML;

typedef struct MonthPointer
{
    ML* HEAD;
    ML* TAIL;
    int count;
    ML* result;

} MP;
// empty list: MP list = {0};

int monthKey(int m, int y);
// returns y * 100 + m, for comparing months. A key, not a status code

int monthFind(MP *l, int m, int y);
// l->result = that month, or MONTH_NOT_FOUND. Never creates

int monthFindOrCreate(MP *l, int m, int y);
// l->result = that month. Creates it, and zero months to fill any gap before HEAD or after TAIL

int monthAdd(MP *l, Date date, const char *category, double amount);
// adds amount to the month's MonthExpense and to that category's total, creating the category node if needed

int monthSubtract(MP *l, Date date, const char *category, double amount);
// the reverse, for delete, edit and undo. Never removes a node, a total below 0 becomes 0

int monthCategoryTotal(const ML *month, const char *category, double *out);
// *out = that category's total in this month, 0 if it has none. Used by Predictor's categoryTrend

int monthPrint(const MP *l);
// one line per month with its total, its categories under it

int monthFree(MP *l);
// frees each month's category list first, then the month, list back to empty

#endif


