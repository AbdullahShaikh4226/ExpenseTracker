#ifndef STORAGE_H
#define STORAGE_H

#include"Errors.h"
#include"ExpenseList.h"
#include"CategoryList.h"

#define  EXPENSE_FILE "data/expenses.csv"
#define  BUDGET_FILE "data/budgets.csv"
#define  EXPENSE_HEADER "id,date,category,amount,note"
#define  BUDGET_HEADER "category,budget"
#define  STORE_LINE 256

int LoadExpenses(const char* path, EP* list, int *bad);     // CHANGED: no const, load adds nodes and sets nextId; added bad for the skipped-line count

int SaveExpenses(const char* path, const EP* list);

int LoadBudgets(const char* path, CP *cats, int *bad);

int SaveBudgets(const char* path, const CP *cats);     // CHANGED: const, save only reads the list

#endif
