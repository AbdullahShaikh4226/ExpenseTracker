# Predictor implementation

Files: `include/Predictor.h` and `src/Predictor.c`, both done and tested on 13-11-2026. Claude wrote them from the plan at Abdullah's request.
Depends on: `Errors.h`, `Date.h`, `ExpenseList.h`, `CategoryList.h` (for `CP` and `strEqualIgnoreCase`), `MonthList.h`. The `.c` also uses `<stdio.h>` and `<math.h>` (`ceil`, `fmax`, `fabs`), so link with `-lm`.

## What it is

Predictor only reads the lists Tracker keeps up to date. It keeps no data of its own, so nothing is malloc'd, changed or freed. Every function returns a status code, and the number comes back through a pointer, the same way `monthCategoryTotal` works.

Real-life picture: a car's "range left: 120 km". It is a guess from how fast you have been using fuel. Predictor makes the same kind of guess from how fast you have been spending.

"Finished months" means every month before today's month. Today's month is only half over, so the forecast, the average and the trends skip it.

## Before it (done 13-11-2026)

| Added | Where | How it works |
|---|---|---|
| `NOT_ENOUGH_DATA` 110 | `Errors.h` | Too few months, before day 5, or no expenses. The caller prints a message instead of a number |
| `static int dayNumber(Date d)` | `Date.c` | Days since 01-01-1900 (that date gives 0): 365 or 366 per year, then `daysInMonth` per month, then `d - 1` |
| `int daysBetween(Date a, Date b)` | `Date.h`, `Date.c` | `dayNumber(b) - dayNumber(a)`, negative if `b` is earlier. 05-10-2026 to 04-11-2026 gives 30 |
| `int weekday(Date d)` | same | `(dayNumber(d) + 1) % 7`, 0 = Sunday. 01-01-1900 was a Monday. 13-11-2026 gives 5 (Friday) |
| `int dateToText(Date d, char *out, int size)` | same | `snprintf` with `%02d-%02d-%04d`. `PARAMETER_NOT_FOUND` if `out` is NULL or `size` is below 11. `Date.c` now includes `Errors.h` |

## The header

| Item | Value | What it is for |
|---|---|---|
| `PRED_MIN_MONTHS` | 3 | Fewer finished months: forecast is the plain average, no trends |
| `PRED_MIN_DAY` | 5 | Projection and run-out day hidden before this day |
| `TREND_BAND` | 0.05 | Slope within ±5% of the average counts as stable |
| `RECUR_MIN_GAP`, `RECUR_MAX_GAP` | 27, 33 | Days between two payments of a monthly bill |
| `RECUR_AMOUNT_BAND` | 0.10 | Two payments within 10% are the same bill |
| `TrendType` | `TREND_FALLING`, `TREND_STABLE`, `TREND_RISING` | The answer from `categoryTrend` |

No struct.

## Static helpers in Predictor.c

| Helper | Does |
|---|---|
| `monthIndex(m, y)` | `y * 12 + m`. Months next to each other differ by 1, also December to January. `monthKey` jumps 202612 to 202701 |
| `fitMonths(months, name, today, &n, &slope, &meanX, &meanY)` | One walk from `HEAD`, stops at today's month. x = month number counted from `HEAD`, y = `MonthExpense` (name NULL) or `monthCategoryTotal`. Adds up n, Σx, Σy, Σxy, Σx². Slope = (nΣxy − ΣxΣy) / (nΣx² − (Σx)²) when n ≥ 2. No array, nothing malloc'd |
| `monthSpent(months, today)` | Today's month total, 0 if no node. `monthFind` can't be used: it takes a non-const list |
| `sameBill(a, b)` | Same category, same note (both `strEqualIgnoreCase`), amounts within 10% |
| `nextMonthSameDay(d)` | Same day next month, cut to the month's last day |

## Functions

| Function | Returns | What it does |
|---|---|---|
| `projectMonthEnd(spent, today, &out)` | `SUCCESS`, 101, `INVALID_AMOUNT`, `INVALID_DATE`, `NOT_ENOUGH_DATA` (before day 5, `out` = spent) | `spent / today.d * daysInMonth(today)` |
| `budgetRunOutDay(spent, budget, today, &out)` | `SUCCESS`, 101, `INVALID_AMOUNT` (budget ≤ 0), `INVALID_DATE`, `NOT_ENOUGH_DATA` | Already over: `out` = today.d (checked before the day-5 rule). Nothing spent: 0. Otherwise `ceil(budget / rate - 1e-9)`, 0 if past month end. The `1e-9` stops an exact 30.0 becoming 31 |
| `forecastNextMonth(months, today, &out)` | `SUCCESS`, 101, `NOT_ENOUGH_DATA` (no finished month) | Under 3 months: their average. Otherwise `meanY + slope * (nextX - meanX)`, where nextX is the month after today's. `fmax` with 0 |
| `movingAverage3(months, today, &out)` | `SUCCESS`, 101, `NOT_ENOUGH_DATA` (under 3) | Ring of 3 totals (`last[count % 3]`), the same trick as `logPrintLast` |
| `categoryTrend(months, name, today, &out)` | `SUCCESS`, 101, `NOT_ENOUGH_DATA` (under 3) | `slope / meanY`: above 0.05 rising, below −0.05 falling, otherwise or average 0 stable |
| `busiestWeekday(expenses, &day, &share)` | `SUCCESS`, 101, `NOT_ENOUGH_DATA` (total 0) | `totals[weekday(date)] += amount` in one walk. Strict `>` keeps the earlier day on a tie |
| `printRecurring(expenses, today)` | `SUCCESS`, 101 | From `TAIL` back over the last 33 days. Skips future expenses, empty notes, and any expense with a newer one of the same category and note. Looks back 27–33 days for `sameBill`. Prints `\| CATEGORY - … \| NOTE - … \| AMOUNT - … \| NEXT DUE - DD-MM-YYYY \|`, or `-NO RECURRING BILLS-` |
| `printPredictions(expenses, cats, months, today)` | `SUCCESS`, 101, `INVALID_DATE` | Six blocks: this month, budgets, next month, category trends, busiest weekday, recurring bills. Each `NOT_ENOUGH_DATA` prints a message |

## How Tracker uses it

- Menu 8: `printPredictions(&t->expenses, &t->categories, &t->months, t->today)`.
- Dashboard: `projectMonthEnd` with this month's total, and `forecastNextMonth`.

## Tests (scratchpad `predt\t_pred.c`, all passed 13-11-2026)

| Test | Expect |
|---|---|
| `projectMonthEnd(5400, 12-10-2026)` | 13950 |
| `projectMonthEnd(900, 03-10-2026)` | `NOT_ENOUGH_DATA`, out 900 |
| `budgetRunOutDay(5400, 12000, 12-10-2026)` | 27 |
| Budget 20000; spent 13000 of 12000; budget 0 | 0; 12; `INVALID_AMOUNT` |
| 4000 of 12000 on day 10 | 30, not 31 |
| Jul–Oct 8000, 9000, 9500, 11000 plus half of Nov, today in Nov | Forecast 12700, average 9833.33 |
| Aug–Oct 10000, 11000, 12000 | 14000 |
| 2 months 8000, 10000 | 9000; average and trend `NOT_ENOUGH_DATA` |
| 9000, 3000, 1000 | 0 |
| Oct–Dec 2026 1000, 2000, 3000, today Jan 2027 | 5000 (year change) |
| Food, Transport, Shopping, Rent, unknown | Rising, falling, stable, stable, stable |
| Busiest weekday, empty list | `NOT_ENOUGH_DATA` |
| 100 on Fri 13-11-2026, 50 on a Monday | Friday, 66.67% |
| Rent 3 payments, Gym 1200 to 1500, Food no note, Net 14 days apart, future Rent | Rent printed once, due 04-12-2026; the rest skipped |
| Full screen and empty screen on day 3 | Every block prints; empty one prints every message |
