#ifndef PREDICTOR_H
#define PREDICTOR_H

#include "Errors.h"
#include "Date.h"
#include "ExpenseList.h"
#include "CategoryList.h"     // CP, and strEqualIgnoreCase for categories and notes
#include "MonthList.h"
// <math.h> (ceil, fmax) only in Predictor.c, link with -lm

// Predictor keeps no data: every function only reads the lists, nothing to create or free
// every function returns SUCCESS or an error code, numbers come back through a pointer
// NOT_ENOUGH_DATA (Errors.h, 110): too few months, before PRED_MIN_DAY, or no expenses. The caller prints a message instead

#define PRED_MIN_MONTHS 3       // fewer finished months: forecast is the plain average, no trends
#define PRED_MIN_DAY 5          // projection and run-out day hidden before this day of the month
#define TREND_BAND 0.05         // slope within +-5% of the average counts as stable
#define RECUR_MIN_GAP 27        // days between two payments of a monthly bill
#define RECUR_MAX_GAP 33
#define RECUR_AMOUNT_BAND 0.10  // two payments within 10% of each other are the same bill

typedef enum TrendType
{
    TREND_FALLING,
    TREND_STABLE,
    TREND_RISING

} TrendType;

// "finished months" = every month before today's month. Today's month is half over, so it is skipped

int projectMonthEnd(double spent, Date today, double *out);
// *out = spent / today.d * daysInMonth(today). 5400 on day 12 of 31 gives 13950
// NOT_ENOUGH_DATA before PRED_MIN_DAY (*out = spent), INVALID_AMOUNT if spent < 0, INVALID_DATE

int budgetRunOutDay(double spent, double budget, Date today, int *out);
// *out = ceil(budget / (spent / today.d)). 12000 at 450 a day gives 27
// *out = today.d if already over, 0 if the budget lasts the month
// INVALID_AMOUNT if budget <= 0 (no budget set), NOT_ENOUGH_DATA before PRED_MIN_DAY, INVALID_DATE

int forecastNextMonth(const MP *months, Date today, double *out);
// *out = next month's total from a least-squares line through the finished months, never below 0
// 1 or 2 finished months: their average. None: NOT_ENOUGH_DATA

int movingAverage3(const MP *months, Date today, double *out);
// *out = average of the last 3 finished months. Under 3: NOT_ENOUGH_DATA

int categoryTrend(const MP *months, const char *name, Date today, TrendType *out);
// same line on one category (monthCategoryTotal). Slope / average above +TREND_BAND rising,
// below -TREND_BAND falling, otherwise or average 0 stable. Under 3 finished months: NOT_ENOUGH_DATA

int busiestWeekday(const EP *expenses, int *day, double *share);
// *day = 0 (Sunday) to 6 with the biggest total, a tie keeps the earlier day
// *share = its percent of all spending. No expenses or total 0: NOT_ENOUGH_DATA

int printRecurring(const EP *expenses, Date today);
// bills from the last RECUR_MAX_GAP days with an earlier match: same category and note,
// amount within RECUR_AMOUNT_BAND, RECUR_MIN_GAP to RECUR_MAX_GAP days before. Prints each with its next due date
// skips an expense if a newer one has the same category and note. Prints -NO RECURRING BILLS- if none
// CHANGED: also skips expenses with an empty note, two "Food" with no note 30 days apart are not a bill

int printPredictions(const EP *expenses, const CP *cats, const MP *months, Date today);
// the prediction screen (menu 8): all of the above in order, a message for each NOT_ENOUGH_DATA

#endif
