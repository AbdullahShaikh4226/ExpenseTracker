#ifndef TRACKER_H
#define TRACKER_H

#include"Errors.h"
#include"Date.h"
#include"ExpenseList.h"
#include"CategoryList.h"
#include"MonthList.h"
#include"UndoStack.h"
#include"ActivityLog.h"
#include"Predictor.h"
#include"Storage.h"
// never Input.h: Tracker and Input sit on the same row of the map, only Utility reads the keyboard

// Tracker is the coordinator: every change goes through one function here, which updates the expense list,
// the category spending, the month totals, the undo stack, the log and both CSV files in the same step
// rule inside every function: every step that can fail (the malloc steps) comes before the first change the user can see

#define TRACK_WARN 0.80         // spending at 80% of a budget prints the warning
#define TRACK_BAR 20            // width of a dashboard bar in characters
#define TRACK_LOG_SHOW 5        // log lines on the dashboard

typedef struct Tracker
{
    EP expenses;        // every expense, oldest at HEAD
    CP categories;      // budget, this month's spending and the two alert flags of each category
    MP months;          // one node per month with its category totals
    USTK undo;          // the actions of this run, newest on top. Empty after a restart
    Date today;         // refreshed by checkMonthRollover
    Date lastSeen;      // the date at the last check, to notice a new month

} Tracker;
// declare one in main: Tracker t; and pass &t everywhere. No globals


int trackerInit(Tracker *t, int *bad);
// empties everything, loads budgets.csv then expenses.csv, then rebuildTotals. *bad = damaged lines skipped in both files
// SUCCESS, PARAMETER_NOT_FOUND, MEM_ALLOCATION_FAIL, INVALID_DATE if the clock gives no real date
// on failure it frees what was loaded itself and saves nothing, so do not call trackerFree after a failed init

int rebuildTotals(Tracker *t);
// month totals, this month's spending and the alert flags worked out again from the expense list in one walk
// prints nothing, logs nothing. SUCCESS, PARAMETER_NOT_FOUND, MEM_ALLOCATION_FAIL

int addExpense(Tracker *t, double amount, const char *category, const char *note, Date date);
// adds one expense everywhere. The new node is in t->expenses.result after SUCCESS or FILE_ERROR
// SUCCESS, PARAMETER_NOT_FOUND, INVALID_AMOUNT, INVALID_DATE, MEM_ALLOCATION_FAIL, FILE_ERROR (added but not saved)

int deleteExpense(Tracker *t, int id);
// takes one expense out everywhere. The node then belongs to the undo stack
// SUCCESS, PARAMETER_NOT_FOUND, ID_NOT_FOUND, MEM_ALLOCATION_FAIL, FILE_ERROR

int editExpense(Tracker *t, int id, double amount, const char *category, const char *note, Date date);
// gives an expense all four new values (pass the old value again for a field that stays). The ID stays the same
// a new date moves the node to its sorted place. Returns the same codes as addExpense plus ID_NOT_FOUND

int undoLast(Tracker *t);
// takes back the newest add, delete or edit. SUCCESS, PARAMETER_NOT_FOUND, STACK_EMPTY, FILE_ERROR

int setBudget(Tracker *t, const char *name, double amount);
// sets a category's monthly budget, 0 removes it, then checks it at once
// SUCCESS, PARAMETER_NOT_FOUND, INVALID_AMOUNT, MEM_ALLOCATION_FAIL, FILE_ERROR

int checkBudget(Tracker *t, const char *name);
// prints and logs the 80% warning and the 100% alert, each once, and clears a flag when spending drops back under it
// SUCCESS, PARAMETER_NOT_FOUND, CATEGORY_NOT_FOUND

int checkMonthRollover(Tracker *t);
// refreshes t->today. In a new month it rebuilds the totals and logs MONTH. SUCCESS, PARAMETER_NOT_FOUND, MEM_ALLOCATION_FAIL

int drawDashboard(Tracker *t);
// today, this month's spending, projection, forecast, one bar per category, the last log lines, undo count
// SUCCESS, PARAMETER_NOT_FOUND

int trackerSave(Tracker *t);
// saves expenses.csv and budgets.csv. SUCCESS, PARAMETER_NOT_FOUND, FILE_ERROR

int trackerFree(Tracker *t);
// saves, then frees every structure. SUCCESS, PARAMETER_NOT_FOUND, FILE_ERROR (everything freed, but the save failed)

#endif
