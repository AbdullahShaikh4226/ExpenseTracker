#include<stdio.h>
#include<math.h>
#include"Predictor.h"

// every function here only reads the lists, nothing is malloc'd or changed
// "finished months" = every month before today's month, today's month is half over

static const char* WEEKDAY_NAME[7] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
static const char* TREND_NAME[3] = {"FALLING", "STABLE", "RISING"};     // same order as TrendType


// ---------------- helpers, only used in this file ----------------

static int monthIndex(int m, int y){

    // months next to each other differ by 1, also December to January
    // monthKey can't be used here: 202612 to 202701 jumps by 89
    return y * 12 + m;
}

static int fitMonths(const MP *months, const char *name, Date today, int *n, double *slope, double *meanX, double *meanY){

    // least-squares line through the finished months, in one walk, no array needed
    // name NULL: uses MonthExpense, otherwise that category's total from monthCategoryTotal
    // x = month number counted from HEAD (HEAD = 1), y = the total

    const ML* temp;
    int todayIndex = monthIndex(today.m, today.y);
    int firstIndex;
    double sumX = 0, sumY = 0, sumXY = 0, sumXX = 0;
    double x, y;

    *n = 0;
    *slope = 0;
    *meanX = 0;
    *meanY = 0;

    if(months->HEAD == NULL)
        return NOT_ENOUGH_DATA;

    firstIndex = monthIndex(months->HEAD->m, months->HEAD->y);

    temp = months->HEAD;
    while(temp != NULL && monthIndex(temp->m, temp->y) < todayIndex){   // stop at today's month, the list is oldest first

        x = monthIndex(temp->m, temp->y) - firstIndex + 1;

        if(name == NULL)
            y = temp->MonthExpense;
        else
            monthCategoryTotal(temp, name, &y);     // 0 if this month has no such category

        (*n)++;
        sumX += x;
        sumY += y;
        sumXY += x * y;
        sumXX += x * x;

        temp = temp->NEXT;
    }

    if(*n == 0)
        return NOT_ENOUGH_DATA;

    *meanX = sumX / *n;
    *meanY = sumY / *n;

    if(*n >= 2)                                     // every x is different, so the bottom is never 0
        *slope = (*n * sumXY - sumX * sumY) / (*n * sumXX - sumX * sumX);

    return SUCCESS;
}

static double monthSpent(const MP *months, Date today){

    // MonthExpense of today's month, 0 if it has no node
    // monthFind can't be used: it takes a non-const MP*

    const ML* temp = months->HEAD;
    int todayIndex = monthIndex(today.m, today.y);

    while(temp != NULL){
        if(monthIndex(temp->m, temp->y) == todayIndex)
            return temp->MonthExpense;
        temp = temp->NEXT;
    }

    return 0;
}

static int sameBill(const EL *a, const EL *b){

    // 1 if same category, same note and the amounts are within RECUR_AMOUNT_BAND of each other

    if(!strEqualIgnoreCase(a->category, b->category))
        return 0;
    if(!strEqualIgnoreCase(a->note, b->note))
        return 0;

    return fabs(a->amount - b->amount) <= RECUR_AMOUNT_BAND * fmax(a->amount, b->amount);
}

static Date nextMonthSameDay(Date d){

    // same day next month, cut to that month's last day: 31-01 gives 28-02 or 29-02

    Date next = {1, d.m + 1, d.y};
    int last;

    if(next.m > 12){
        next.m = 1;
        next.y++;
    }

    last = daysInMonth(next);
    next.d = (d.d > last) ? last : d.d;

    return next;
}


// ---------------- this month ----------------

int projectMonthEnd(double spent, Date today, double *out){

    if(out == NULL)
        return PARAMETER_NOT_FOUND;

    if(spent < 0)
        return INVALID_AMOUNT;

    if(!validateDate(today))
        return INVALID_DATE;

    if(today.d < PRED_MIN_DAY){             // one big expense on day 1 would make the projection meaningless
        *out = spent;
        return NOT_ENOUGH_DATA;
    }

    *out = spent / today.d * daysInMonth(today);
    return SUCCESS;
}

int budgetRunOutDay(double spent, double budget, Date today, int *out){

    double rate;
    int day;

    if(out == NULL)
        return PARAMETER_NOT_FOUND;

    *out = 0;                               // every early return leaves a known value

    if(budget <= 0 || spent < 0)
        return INVALID_AMOUNT;

    if(!validateDate(today))
        return INVALID_DATE;

    if(spent >= budget){                    // already over is a fact, not a guess, so before the day check
        *out = today.d;
        return SUCCESS;
    }

    if(today.d < PRED_MIN_DAY)
        return NOT_ENOUGH_DATA;

    if(spent == 0)                          // nothing spent, the budget lasts the month
        return SUCCESS;

    rate = spent / today.d;
    day = (int)ceil(budget / rate - 1e-9);  // 1e-9 so an exact 30.0 stored as 30.0000001 doesn't become 31

    if(day <= daysInMonth(today))
        *out = day;

    return SUCCESS;
}


// ---------------- finished months ----------------

int forecastNextMonth(const MP *months, Date today, double *out){

    int n, status;
    double slope, meanX, meanY, nextX;

    if(months == NULL || out == NULL)
        return PARAMETER_NOT_FOUND;

    *out = 0;

    status = fitMonths(months, NULL, today, &n, &slope, &meanX, &meanY);
    if(status != SUCCESS)
        return status;

    if(n < PRED_MIN_MONTHS){
        *out = meanY;                       // 1 or 2 months: a line through them means nothing, use the average
    }
    else{
        // next month's x: today's month + 1, counted from HEAD the same way fitMonths counts
        nextX = monthIndex(today.m, today.y) + 1 - monthIndex(months->HEAD->m, months->HEAD->y) + 1;
        *out = meanY + slope * (nextX - meanX);
    }

    *out = fmax(*out, 0);                   // a falling line can go below 0, spending can't
    return SUCCESS;
}

int movingAverage3(const MP *months, Date today, double *out){

    const ML* temp;
    double last[3];                         // ring of the last 3 totals, same trick as logPrintLast
    int count = 0;
    int todayIndex = monthIndex(today.m, today.y);

    if(months == NULL || out == NULL)
        return PARAMETER_NOT_FOUND;

    *out = 0;

    temp = months->HEAD;
    while(temp != NULL && monthIndex(temp->m, temp->y) < todayIndex){
        last[count % 3] = temp->MonthExpense;   // each new month overwrites the oldest
        count++;
        temp = temp->NEXT;
    }

    if(count < 3)
        return NOT_ENOUGH_DATA;

    *out = (last[0] + last[1] + last[2]) / 3;   // order doesn't matter for an average
    return SUCCESS;
}

int categoryTrend(const MP *months, const char *name, Date today, TrendType *out){

    int n, status;
    double slope, meanX, meanY, ratio;

    if(months == NULL || name == NULL || out == NULL)
        return PARAMETER_NOT_FOUND;

    *out = TREND_STABLE;

    status = fitMonths(months, name, today, &n, &slope, &meanX, &meanY);
    if(status != SUCCESS || n < PRED_MIN_MONTHS)
        return NOT_ENOUGH_DATA;

    if(meanY <= 0)                          // category never used, also stops a divide by 0
        return SUCCESS;

    ratio = slope / meanY;                  // change per month as a part of the average

    if(ratio > TREND_BAND)
        *out = TREND_RISING;
    else if(ratio < -TREND_BAND)
        *out = TREND_FALLING;

    return SUCCESS;
}


// ---------------- whole expense list ----------------

int busiestWeekday(const EP *expenses, int *day, double *share){

    const EL* temp;
    double totals[7] = {0};
    double total = 0;
    int best = 0;
    int i;

    if(expenses == NULL || day == NULL || share == NULL)
        return PARAMETER_NOT_FOUND;

    *day = 0;
    *share = 0;

    temp = expenses->HEAD;
    while(temp != NULL){
        totals[weekday(temp->date)] += temp->amount;
        total += temp->amount;
        temp = temp->NEXT;
    }

    if(total <= 0)
        return NOT_ENOUGH_DATA;

    for(i = 1; i < 7; i++){
        if(totals[i] > totals[best])        // > not >=, so a tie keeps the earlier day
            best = i;
    }

    *day = best;
    *share = totals[best] / total * 100;
    return SUCCESS;
}

int printRecurring(const EP *expenses, Date today){

    const EL* i;
    const EL* j;
    const EL* k;
    int found = 0;
    int skip, gap;
    char due[11];

    if(expenses == NULL)
        return PARAMETER_NOT_FOUND;

    for(i = expenses->TAIL; i != NULL; i = i->PREV){

        if(dateKey(i->date) > dateKey(today))           // future expense, not paid yet
            continue;

        if(daysBetween(i->date, today) > RECUR_MAX_GAP) // sorted list: everything before i is older too
            break;

        if(i->note[0] == '\0')                          // two "Food" with no note 30 days apart are not a bill
            continue;

        // a newer copy of the same bill speaks for it, so the bill prints once, not once per pair
        skip = 0;
        for(k = i->NEXT; k != NULL; k = k->NEXT){
            if(dateKey(k->date) <= dateKey(today) &&
               strEqualIgnoreCase(k->category, i->category) &&
               strEqualIgnoreCase(k->note, i->note)){
                skip = 1;
                break;
            }
        }
        if(skip)
            continue;

        // look back for the payment before it
        for(j = i->PREV; j != NULL; j = j->PREV){

            gap = daysBetween(j->date, i->date);
            if(gap > RECUR_MAX_GAP)
                break;

            if(gap >= RECUR_MIN_GAP && sameBill(i, j)){
                dateToText(nextMonthSameDay(i->date), due, sizeof due);
                printf("| CATEGORY - %s | NOTE - %s | AMOUNT - %.2f | NEXT DUE - %s | \n", i->category, i->note, i->amount, due);
                found++;
                break;
            }
        }
    }

    if(found == 0)
        printf("-NO RECURRING BILLS-\n");

    return SUCCESS;
}


// ---------------- the screen ----------------

int printPredictions(const EP *expenses, const CP *cats, const MP *months, Date today){

    const CL* cat;
    double spent, value, average, share;
    int day, shown, status;
    TrendType trend;

    if(expenses == NULL || cats == NULL || months == NULL)
        return PARAMETER_NOT_FOUND;

    if(!validateDate(today))
        return INVALID_DATE;

    printf("===== PREDICTIONS =====\n");

    // 1. this month
    spent = monthSpent(months, today);
    printf("\n-- This month --\n");
    printf("So far: %.2f (day %d of %d)\n", spent, today.d, daysInMonth(today));
    if(projectMonthEnd(spent, today, &value) == SUCCESS)
        printf("Month-end projection: %.2f\n", value);
    else
        printf("Projection shown from day %d\n", PRED_MIN_DAY);

    // 2. budgets
    printf("\n-- Budgets --\n");
    if(today.d < PRED_MIN_DAY){
        printf("Run-out days shown from day %d\n", PRED_MIN_DAY);
    }
    else{
        shown = 0;
        for(cat = cats->HEAD; cat != NULL; cat = cat->NEXT){

            if(cat->MonthlyBudget <= 0)                 // no budget set
                continue;
            shown++;

            if(cat->MonthlyExpenditure >= cat->MonthlyBudget){
                printf("%s: OVER BUDGET (%.2f of %.2f)\n", cat->CategoryName, cat->MonthlyExpenditure, cat->MonthlyBudget);
            }
            else if(budgetRunOutDay(cat->MonthlyExpenditure, cat->MonthlyBudget, today, &day) == SUCCESS){
                if(day == 0)
                    printf("%s: lasts the month\n", cat->CategoryName);
                else
                    printf("%s: runs out on day %d\n", cat->CategoryName, day);
            }
        }
        if(shown == 0)
            printf("-NO BUDGETS SET-\n");
    }

    // 3. next month
    printf("\n-- Next month --\n");
    if(forecastNextMonth(months, today, &value) == NOT_ENOUGH_DATA){
        printf("No finished month yet\n");
    }
    else if(movingAverage3(months, today, &average) == SUCCESS){
        printf("Forecast: %.2f\n", value);
        printf("Last 3 months average: %.2f\n", average);
    }
    else{
        printf("Forecast: %.2f (average of the finished months, need %d for a trend line)\n", value, PRED_MIN_MONTHS);
    }

    // 4. category trends
    printf("\n-- Category trends --\n");
    if(cats->HEAD == NULL)
        printf("-NO CATEGORIES YET-\n");

    for(cat = cats->HEAD; cat != NULL; cat = cat->NEXT){
        status = categoryTrend(months, cat->CategoryName, today, &trend);
        if(status == NOT_ENOUGH_DATA){                  // same for every category, so print it once
            printf("Need %d months of data for trends\n", PRED_MIN_MONTHS);
            break;
        }
        if(status == SUCCESS)
            printf("%s: %s\n", cat->CategoryName, TREND_NAME[trend]);
    }

    // 5. busiest weekday
    printf("\n-- Busiest weekday --\n");
    if(busiestWeekday(expenses, &day, &share) == SUCCESS)
        printf("%s, %.1f%% of all spending\n", WEEKDAY_NAME[day], share);
    else
        printf("-NO EXPENSES YET-\n");

    // 6. recurring bills
    printf("\n-- Recurring bills --\n");
    printRecurring(expenses, today);

    return SUCCESS;
}
