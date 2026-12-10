#include"Tracker.h"
#include<stdio.h>
#include<stdlib.h>      // malloc, free
#include<string.h>


// ---------------- static helpers ----------------

static int sameMonth(Date a, Date b){

    // 1 if both dates are in the same month of the same year, 0 if not
    return a.m == b.m && a.y == b.y;
}


static int copyExpense(const EL* src, EL** copy){

    // the undo snapshot: a malloc'd copy of the whole node, not linked to anything

    EL* n = (EL*)malloc(sizeof(EL));
    if(n == NULL)
        return MEM_ALLOCATION_FAIL;

    *n = *src;              // copies every field at once
    n->NEXT = NULL;
    n->PREV = NULL;

    *copy = n;
    return SUCCESS;
}


static void copyValues(EL* dst, const EL* src){

    // the four values the user can change. Never the ID, NEXT, PREV or Position
    dst->amount = src->amount;
    snprintf(dst->category, sizeof dst->category, "%s", src->category);
    snprintf(dst->note, sizeof dst->note, "%s", src->note);
    dst->date = src->date;
}


static void logAction(const char* action, const char* text){

    // a log that cannot be written must not stop the action, so the result is ignored
    logPush(action, text);
}


static int changeSpent(Tracker* t, const char* name, Date date, double delta){

    // this month's spending of one category goes up or down. An expense of another month never touches it
    // the budget is not checked here: an edit takes the old amount off and adds the new one, and a check
    // between the two would clear the flag and print the same warning again. The caller checks once at the end

    if(!sameMonth(date, t->today))
        return SUCCESS;

    int status = catFind(&t->categories, name);
    if(status != SUCCESS)
        return status;

    CL* cat = t->categories.result;
    cat->MonthlyExpenditure += delta;
    if(cat->MonthlyExpenditure < 0.005)         // double subtraction can leave -0.0000001 or 0.0000001
        cat->MonthlyExpenditure = 0;

    return SUCCESS;
}


static void freeAll(Tracker* t){

    // frees the four structures without saving, used by a failed trackerInit and by trackerFree
    undoClear(&t->undo);
    listFree(&t->expenses);
    catFree(&t->categories);
    monthFree(&t->months);
}


// ---------------- start and stop ----------------

int trackerInit(Tracker *t, int *bad){

    if(t == NULL || bad == NULL)
        return PARAMETER_NOT_FOUND;
    *bad = 0;

    memset(t, 0, sizeof *t);            // every list empty, every pointer NULL, every count 0
    t->expenses.nextId = 1;
    t->expenses.nextPosition = 1;

    t->today = getTodayDate();
    if(!validateDate(t->today))
        return INVALID_DATE;
    t->lastSeen = t->today;

    int badBudgets = 0;
    int badExpenses = 0;

    // budgets first, so the categories come back in their old order and keep their menu numbers
    int status = LoadBudgets(BUDGET_FILE, &t->categories, &badBudgets);
    if(status == SUCCESS)
        status = LoadExpenses(EXPENSE_FILE, &t->expenses, &badExpenses);
    if(status == SUCCESS)
        status = rebuildTotals(t);

    *bad = badBudgets + badExpenses;

    if(status != SUCCESS){
        freeAll(t);                     // not trackerFree: that would save a half-loaded list over the good file
        return status;
    }

    return SUCCESS;
}


int rebuildTotals(Tracker *t){

    if(t == NULL)
        return PARAMETER_NOT_FOUND;

    monthFree(&t->months);              // totals start from 0, budgets stay
    catResetMonth(&t->categories);

    EL* temp;
    temp = t->expenses.HEAD;

    while(temp != NULL){

        int status = catFindOrCreate(&t->categories, temp->category);
        if(status != SUCCESS)
            return status;

        CL* cat = t->categories.result;

        status = monthAdd(&t->months, temp->date, cat->CategoryName, temp->amount);
        if(status != SUCCESS)
            return status;

        if(sameMonth(temp->date, t->today))
            cat->MonthlyExpenditure += temp->amount;

        temp = temp->NEXT;
    }

    // alert flags set silently, so a restart does not print or log the same alert again
    CL* cat;
    cat = t->categories.HEAD;

    while(cat != NULL){
        if(cat->MonthlyBudget > 0){
            cat->alert80 = cat->MonthlyExpenditure >= TRACK_WARN * cat->MonthlyBudget;
            cat->alert100 = cat->MonthlyExpenditure >= cat->MonthlyBudget;
        }
        cat = cat->NEXT;
    }

    return SUCCESS;
}


int trackerSave(Tracker *t){

    if(t == NULL)
        return PARAMETER_NOT_FOUND;

    int status = SaveExpenses(EXPENSE_FILE, &t->expenses);
    int status2 = SaveBudgets(BUDGET_FILE, &t->categories);    // tried even if the first one failed

    if(status != SUCCESS)
        return status;
    return status2;
}


int trackerFree(Tracker *t){

    if(t == NULL)
        return PARAMETER_NOT_FOUND;

    int status = trackerSave(t);        // remembered, the structures are freed either way
    freeAll(t);
    return status;
}


// ---------------- changes ----------------

int addExpense(Tracker *t, double amount, const char *category, const char *note, Date date){

    if(t == NULL || category == NULL || note == NULL || category[0] == '\0')
        return PARAMETER_NOT_FOUND;
    if(amount <= 0)
        return INVALID_AMOUNT;
    if(!validateDate(date))
        return INVALID_DATE;

    // steps that can fail
    int status = catFindOrCreate(&t->categories, category);
    if(status != SUCCESS)
        return status;

    char name[24];                      // the stored spelling: "food" becomes "Food" if Food exists
    snprintf(name, sizeof name, "%s", t->categories.result->CategoryName);

    status = createNode(&t->expenses, amount, name, note, date);
    if(status != SUCCESS)
        return status;
    EL* node = t->expenses.result;

    EL* copy;
    status = copyExpense(node, &copy);
    if(status != SUCCESS){
        free(node);
        t->expenses.result = NULL;
        return status;
    }

    status = monthAdd(&t->months, date, name, amount);
    if(status != SUCCESS){
        free(node);
        free(copy);
        t->expenses.result = NULL;
        return status;
    }

    status = undoPush(&t->undo, ACT_ADD, copy);
    if(status != SUCCESS){
        monthSubtract(&t->months, date, name, amount);
        free(node);
        free(copy);
        t->expenses.result = NULL;
        return status;
    }

    // steps that cannot fail
    insertList(&t->expenses, node);
    changeSpent(t, name, date, amount);
    checkBudget(t, name);

    char text[LOG_TEXT];
    char dateText[11];
    dateToText(date, dateText, sizeof dateText);
    snprintf(text, sizeof text, "#%d %s %.2f %s %s", node->ID, name, amount, dateText, node->note);
    logAction("ADD", text);

    t->expenses.result = node;          // for the caller, to show the new row
    return trackerSave(t);
}


int deleteExpense(Tracker *t, int id){

    if(t == NULL)
        return PARAMETER_NOT_FOUND;

    int status = listUnlink(&t->expenses, id);
    if(status != SUCCESS)
        return status;
    EL* node = t->expenses.result;

    status = undoPush(&t->undo, ACT_DELETE, node);
    if(status != SUCCESS){
        insertList(&t->expenses, node);     // put it back, nothing changed
        return status;
    }

    monthSubtract(&t->months, node->date, node->category, node->amount);
    changeSpent(t, node->category, node->date, -node->amount);
    checkBudget(t, node->category);         // a flag clears when spending drops back under its mark

    char text[LOG_TEXT];
    char dateText[11];
    dateToText(node->date, dateText, sizeof dateText);
    snprintf(text, sizeof text, "#%d %s %.2f %s", node->ID, node->category, node->amount, dateText);
    logAction("DELETE", text);

    return trackerSave(t);              // the node is not freed: the undo stack owns it now
}


int editExpense(Tracker *t, int id, double amount, const char *category, const char *note, Date date){

    if(t == NULL || category == NULL || note == NULL || category[0] == '\0')
        return PARAMETER_NOT_FOUND;
    if(amount <= 0)
        return INVALID_AMOUNT;
    if(!validateDate(date))
        return INVALID_DATE;

    int status = findById(&t->expenses, id);
    if(status != SUCCESS)
        return status;
    EL* node = t->expenses.result;

    // steps that can fail
    status = catFindOrCreate(&t->categories, category);
    if(status != SUCCESS)
        return status;

    char name[24];
    snprintf(name, sizeof name, "%s", t->categories.result->CategoryName);

    EL* copy;                           // the old values, for undo
    status = copyExpense(node, &copy);
    if(status != SUCCESS)
        return status;

    status = monthAdd(&t->months, date, name, amount);     // new totals first: this is the step that can fail
    if(status != SUCCESS){
        free(copy);
        return status;
    }

    status = undoPush(&t->undo, ACT_EDIT, copy);
    if(status != SUCCESS){
        monthSubtract(&t->months, date, name, amount);
        free(copy);
        return status;
    }

    // steps that cannot fail
    monthSubtract(&t->months, copy->date, copy->category, copy->amount);
    changeSpent(t, copy->category, copy->date, -copy->amount);

    EL newValues;
    newValues.amount = amount;
    snprintf(newValues.category, sizeof newValues.category, "%s", name);
    snprintf(newValues.note, sizeof newValues.note, "%s", note);
    newValues.date = date;

    if(dateKey(date) != dateKey(copy->date)){       // a new date: out and back in, so the list stays sorted
        listUnlink(&t->expenses, id);
        copyValues(node, &newValues);
        insertList(&t->expenses, node);
    }
    else
        copyValues(node, &newValues);

    changeSpent(t, name, date, amount);

    checkBudget(t, name);                   // once, with the final numbers
    if(!strEqualIgnoreCase(name, copy->category))
        checkBudget(t, copy->category);     // the old category's spending went down

    char text[LOG_TEXT];
    snprintf(text, sizeof text, "#%d %s %.2f -> %s %.2f", id, copy->category, copy->amount, name, amount);
    logAction("EDIT", text);

    t->expenses.result = node;
    return trackerSave(t);
}


int undoLast(Tracker *t){

    if(t == NULL)
        return PARAMETER_NOT_FOUND;

    int status = undoPop(&t->undo);
    if(status != SUCCESS)               // STACK_EMPTY: nothing to undo
        return status;

    USTKD* popped = t->undo.result;
    EL* snap = popped->DATA;
    char text[LOG_TEXT];

    if(popped->type == ACT_ADD){

        // snap is a copy of the added expense: take the real one out and free both
        if(listUnlink(&t->expenses, snap->ID) == SUCCESS){
            EL* real = t->expenses.result;
            monthSubtract(&t->months, real->date, real->category, real->amount);
            changeSpent(t, real->category, real->date, -real->amount);
            checkBudget(t, real->category);
            free(real);
        }
        snprintf(text, sizeof text, "ADD #%d", snap->ID);
        free(snap);
    }
    else if(popped->type == ACT_DELETE){

        // snap is the real node: back into the list, the list owns it again
        insertList(&t->expenses, snap);
        monthAdd(&t->months, snap->date, snap->category, snap->amount);     // the month and category nodes still exist, nothing is malloc'd
        changeSpent(t, snap->category, snap->date, snap->amount);
        checkBudget(t, snap->category);
        snprintf(text, sizeof text, "DELETE #%d", snap->ID);
    }
    else{

        // ACT_EDIT: snap holds the old values
        if(findById(&t->expenses, snap->ID) == SUCCESS){
            EL* node = t->expenses.result;

            char editedName[24];            // the category before the undo, checked again at the end
            snprintf(editedName, sizeof editedName, "%s", node->category);

            monthSubtract(&t->months, node->date, node->category, node->amount);
            changeSpent(t, node->category, node->date, -node->amount);
            monthAdd(&t->months, snap->date, snap->category, snap->amount);    // these nodes existed before the edit

            if(dateKey(node->date) != dateKey(snap->date)){
                listUnlink(&t->expenses, snap->ID);
                copyValues(node, snap);
                insertList(&t->expenses, node);
            }
            else
                copyValues(node, snap);

            changeSpent(t, snap->category, snap->date, snap->amount);

            checkBudget(t, snap->category);
            if(!strEqualIgnoreCase(editedName, snap->category))
                checkBudget(t, editedName);
        }
        snprintf(text, sizeof text, "EDIT #%d", snap->ID);
        free(snap);
    }

    free(popped);
    t->undo.result = NULL;

    logAction("UNDO", text);
    return trackerSave(t);
}


int setBudget(Tracker *t, const char *name, double amount){

    if(t == NULL || name == NULL || name[0] == '\0')
        return PARAMETER_NOT_FOUND;

    int status = catSetBudget(&t->categories, name, amount);   // rejects amount < 0, creates the category if new, clears the flags
    if(status != SUCCESS)
        return status;

    char stored[24];
    snprintf(stored, sizeof stored, "%s", t->categories.result->CategoryName);

    char text[LOG_TEXT];
    snprintf(text, sizeof text, "%s %.2f", stored, amount);
    logAction("BUDGET", text);

    checkBudget(t, stored);             // spending may already be past a mark of the new budget
    return trackerSave(t);
}


int checkBudget(Tracker *t, const char *name){

    if(t == NULL || name == NULL)
        return PARAMETER_NOT_FOUND;

    int status = catFind(&t->categories, name);
    if(status != SUCCESS)
        return status;

    CL* cat = t->categories.result;
    double spent = cat->MonthlyExpenditure;
    double budget = cat->MonthlyBudget;
    char text[LOG_TEXT];

    if(budget <= 0){                    // no budget, nothing to warn about
        cat->alert80 = 0;
        cat->alert100 = 0;
        return SUCCESS;
    }

    if(spent >= budget && !cat->alert100){
        printf("ALERT: %s is over budget (%.2f of %.2f)\n", cat->CategoryName, spent, budget);
        snprintf(text, sizeof text, "%s over budget (%.2f of %.2f)", cat->CategoryName, spent, budget);
        logAction("ALERT", text);
        cat->alert100 = 1;
        cat->alert80 = 1;               // past 100 is also past 80, so the warning is not printed after the alert
    }
    else if(spent >= TRACK_WARN * budget && !cat->alert80){
        printf("WARNING: %s has used %.0f%% of its budget (%.2f of %.2f)\n", cat->CategoryName, spent / budget * 100, spent, budget);
        snprintf(text, sizeof text, "%s at %.0f%% (%.2f of %.2f)", cat->CategoryName, spent / budget * 100, spent, budget);
        logAction("ALERT", text);
        cat->alert80 = 1;
    }

    // spending dropped back under a mark: the message may be shown again next time
    if(spent < budget)
        cat->alert100 = 0;
    if(spent < TRACK_WARN * budget)
        cat->alert80 = 0;

    return SUCCESS;
}


int checkMonthRollover(Tracker *t){

    if(t == NULL)
        return PARAMETER_NOT_FOUND;

    Date now = getTodayDate();
    if(!validateDate(now))              // the clock failed: keep the old today
        return SUCCESS;

    t->today = now;                     // the day matters to Predictor too
    if(sameMonth(now, t->lastSeen))
        return SUCCESS;

    int status = rebuildTotals(t);      // new month: this month's spending and the flags start again
    if(status != SUCCESS)
        return status;

    char text[LOG_TEXT];
    snprintf(text, sizeof text, "%02d-%04d started, spending reset", now.m, now.y);
    logAction("MONTH", text);

    t->lastSeen = now;
    return SUCCESS;
}


// ---------------- screen ----------------

int drawDashboard(Tracker *t){

    if(t == NULL)
        return PARAMETER_NOT_FOUND;

    char dateText[11];
    dateToText(t->today, dateText, sizeof dateText);
    printf("===== DASHBOARD ===== %s\n", dateText);

    // this month
    double spent = 0;
    if(monthFind(&t->months, t->today.m, t->today.y) == SUCCESS)
        spent = t->months.result->MonthExpense;

    printf("-- This month --\n");
    printf("| SPENT - %.2f | \n", spent);

    double value;
    if(projectMonthEnd(spent, t->today, &value) == SUCCESS)
        printf("| PROJECTED MONTH END - %.2f | \n", value);
    else
        printf("| PROJECTED MONTH END - shown from day %d | \n", PRED_MIN_DAY);

    if(forecastNextMonth(&t->months, t->today, &value) == SUCCESS)
        printf("| NEXT MONTH FORECAST - %.2f | \n", value);
    else
        printf("| NEXT MONTH FORECAST - no finished month yet | \n");

    // one row per category
    printf("-- Categories --\n");
    CL* cat;
    cat = t->categories.HEAD;

    if(cat == NULL)
        printf("-NO CATEGORIES YET-\n");

    while(cat != NULL){

        if(cat->MonthlyBudget > 0){
            double used = cat->MonthlyExpenditure / cat->MonthlyBudget;
            int filled = (int)(used * TRACK_BAR + 0.5);     // rounded to the nearest character
            if(filled > TRACK_BAR)
                filled = TRACK_BAR;

            char bar[TRACK_BAR + 1];
            for(int i = 0; i < TRACK_BAR; i++)
                bar[i] = i < filled ? '#' : '.';
            bar[TRACK_BAR] = '\0';

            printf("| CATEGORY - %s | SPENT - %.2f | BUDGET - %.2f | USED - %.0f%% | [%s]%s | \n",
                   cat->CategoryName, cat->MonthlyExpenditure, cat->MonthlyBudget, used * 100, bar,
                   used >= 1 ? " OVER" : (used >= TRACK_WARN ? " !" : ""));
        }
        else
            printf("| CATEGORY - %s | SPENT - %.2f | no budget | \n", cat->CategoryName, cat->MonthlyExpenditure);

        cat = cat->NEXT;
    }

    printf("-- Last actions --\n");
    logPrintLast(TRACK_LOG_SHOW);

    printf("| UNDO AVAILABLE - %d | \n", t->undo.count);
    return SUCCESS;
}
