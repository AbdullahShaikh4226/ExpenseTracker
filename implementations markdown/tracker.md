# Tracker implementation

Status: done and tested 14-11-2026, written by Claude from this plan. Section 11 lists what differs from it. Files: `include/Tracker.h` and `src/Tracker.c`.
This plan follows the artifact's Tracker section (11 functions). Section 2 lists where it differs, and why.

## 0. Before Tracker

| Needed | State |
|---|---|
| ExpenseList, CategoryList, MonthList, UndoStack, ActivityLog, Predictor, Storage, Date | Done |
| The `data/` folder | Exists |
| Input | Not needed. Tracker never reads the keyboard and must not include `Input.h` (same row on the map) |
| The `undoPop` comment in `UndoStack.h` | Still says "returns the snapshot". It returns a status, and the popped node is in `s->result` |

## 1. What Tracker does

Tracker is the coordinator. One struct holds every structure. Each change the user makes goes through one Tracker function, which updates all of them in the same step:
- the expense list;
- the category's spending;
- the month totals;
- the undo stack;
- the log;
- the two CSV files.

Nothing else changes more than one structure, so the numbers can never disagree.

Real-life picture: a shop cashier. For every sale the cashier does four things together: puts the money in the till, writes the sale in the ledger, updates the stock book, and adds it to today's total. If only the cashier is allowed to do this, the four books always agree. Tracker is that cashier.

**The one rule for every function: do everything that can fail first.**
Think of booking a group trip. You buy all the tickets first, and only then tell everyone the trip is on. If one ticket fails, nobody has been told anything wrong.
- Steps that can fail are the ones that `malloc`: `createNode`, the snapshot copy, `catFindOrCreate`, `monthAdd` and `undoPush`.
- Steps that cannot fail are `insertList`, changing a number, and copying fields.
- Each function does the first group, then the second. If a step in the first group fails, it frees what it made and returns the code, and nothing the user can see has changed.

## 2. Changes from the artifact

| Artifact said | Plan | Why |
|---|---|---|
| `trackerInit(t)` | `trackerInit(Tracker *t, int *bad)` | `*bad` = damaged lines skipped in both files, so `main.c` can print "Skipped N damaged lines" |
| Saving is inside each function | Still inside, but through one public `trackerSave(t)` | A new category from `addExpense` must reach `budgets.csv` too, so both files are saved every time |
| `checkMonthRollover` calls `catResetMonth` | It calls `rebuildTotals`, which starts with `catResetMonth` | One code path for "work out this month's spending", used at start-up and at a new month |
| The alert flags after a restart | `rebuildTotals` sets them silently | A restart must not print or log the same alert again |
| (not said) | The expense stores the category's own spelling | `add 250 food` when `Food` exists is stored as `Food`, so every list and filter shows one name |
| (not said) | `FILE_ERROR` from a change means "done in memory, not saved" | The change is kept. Utility prints the warning |

## 3. Tracker.h

Includes: the guard, then `Errors.h`, `Date.h`, `ExpenseList.h`, `CategoryList.h`, `MonthList.h`, `UndoStack.h`, `ActivityLog.h`, `Predictor.h` and `Storage.h`. Anything that includes `Tracker.h` gets every module.

| Define | Value | Why |
|---|---|---|
| `TRACK_WARN` | 0.80 | Spending at 80% of the budget prints the warning |
| `TRACK_BAR` | 20 | Width of a dashboard bar in characters |
| `TRACK_LOG_SHOW` | 5 | Log lines on the dashboard |

The struct, `typedef struct Tracker { ... } Tracker;`:

| Field | Type | Holds |
|---|---|---|
| `expenses` | `EP` | Every expense, oldest at HEAD |
| `categories` | `CP` | Every category: budget, this month's spending, the two alert flags |
| `months` | `MP` | One node per month with its category totals |
| `undo` | `USTK` | The actions of this run, newest on top. Empty after a restart |
| `today` | `Date` | Today's date. Refreshed by `checkMonthRollover` |
| `lastSeen` | `Date` | The date at the last check, to notice a new month |

Declare one in `main`: `Tracker t;` and pass `&t` everywhere. No globals.

| Prototype | Returns |
|---|---|
| `int trackerInit(Tracker *t, int *bad)` | `SUCCESS`, `PARAMETER_NOT_FOUND`, `MEM_ALLOCATION_FAIL`, `INVALID_DATE` (the clock gave no date) |
| `int rebuildTotals(Tracker *t)` | `SUCCESS`, `PARAMETER_NOT_FOUND`, `MEM_ALLOCATION_FAIL` |
| `int addExpense(Tracker *t, double amount, const char *category, const char *note, Date date)` | `SUCCESS`, `PARAMETER_NOT_FOUND`, `INVALID_AMOUNT`, `INVALID_DATE`, `MEM_ALLOCATION_FAIL`, `FILE_ERROR` (added, not saved). The new node is in `t->expenses.result` |
| `int deleteExpense(Tracker *t, int id)` | `SUCCESS`, `PARAMETER_NOT_FOUND`, `ID_NOT_FOUND`, `MEM_ALLOCATION_FAIL`, `FILE_ERROR` |
| `int editExpense(Tracker *t, int id, double amount, const char *category, const char *note, Date date)` | The same as `addExpense`, plus `ID_NOT_FOUND`. The caller passes all four new values, and repeats the old value for a field that stays |
| `int undoLast(Tracker *t)` | `SUCCESS`, `PARAMETER_NOT_FOUND`, `STACK_EMPTY`, `FILE_ERROR` |
| `int setBudget(Tracker *t, const char *name, double amount)` | `SUCCESS`, `PARAMETER_NOT_FOUND`, `INVALID_AMOUNT`, `MEM_ALLOCATION_FAIL`, `FILE_ERROR`. Amount 0 removes the budget |
| `int checkBudget(Tracker *t, const char *name)` | `SUCCESS`, `PARAMETER_NOT_FOUND`, `CATEGORY_NOT_FOUND` |
| `int checkMonthRollover(Tracker *t)` | `SUCCESS`, `PARAMETER_NOT_FOUND`, `MEM_ALLOCATION_FAIL` |
| `int drawDashboard(Tracker *t)` | `SUCCESS`, `PARAMETER_NOT_FOUND` |
| `int trackerSave(Tracker *t)` | `SUCCESS`, `PARAMETER_NOT_FOUND`, `FILE_ERROR` |
| `int trackerFree(Tracker *t)` | `SUCCESS`, `PARAMETER_NOT_FOUND`, `FILE_ERROR` (freed, but the last save failed) |

## 4. Static helpers in Tracker.c

| Helper | Gives | Does |
|---|---|---|
| `sameMonth(a, b)` | 1 or 0 | 1 if `a.m == b.m` and `a.y == b.y` |
| `copyExpense(src, &copy)` | status | `malloc` one `EL`, copy the whole struct, set `NEXT` and `PREV` to NULL. `MEM_ALLOCATION_FAIL` if `malloc` fails. This is the undo snapshot |
| `copyValues(dst, src)` | nothing to fail | Copies amount, category, note and date. Never the ID, `NEXT`, `PREV` or `Position` |
| `changeSpent(t, name, date, delta)` | status | Only if `date` is in today's month: `catFind`, add `delta` to `MonthlyExpenditure`, a result below 0 becomes 0, then `checkBudget`. Expenses of other months do not touch this month's spending |
| `logAction(action, text)` | nothing | `logPush(action, text)`, and the result is ignored. A log that cannot be written must not stop the action |

Build each log text with `snprintf` into a local `char text[LOG_TEXT]`.

## 5. The functions step by step

### trackerInit

| Step | Does |
|---|---|
| 1 | `t` or `bad` NULL: `PARAMETER_NOT_FOUND`. Set `*bad = 0` |
| 2 | Empty everything: `expenses` all 0 with `nextId = 1`, `categories`, `months` and `undo` all 0 |
| 3 | `today = getTodayDate()`. If `validateDate(today)` is 0, return `INVALID_DATE`. `lastSeen = today` |
| 4 | `LoadBudgets(BUDGET_FILE, ...)` first, so the categories come back in their old order and keep their menu numbers |
| 5 | `LoadExpenses(EXPENSE_FILE, ...)`. Add both bad-line counts into `*bad` |
| 6 | `rebuildTotals(t)` |
| 7 | If step 4, 5 or 6 fails: free the four structures (not `trackerFree`, which would save an incomplete list over the good file) and return the code |

### rebuildTotals

One walk over the expenses. It logs nothing, prints nothing, and pushes no undo.

| Step | Does |
|---|---|
| 1 | `monthFree(&t->months)` and `catResetMonth(&t->categories)`: totals start from 0, budgets stay |
| 2 | For each expense from HEAD: `catFindOrCreate` its category, then `monthAdd(date, category, amount)` |
| 3 | In the same loop: if `sameMonth(date, t->today)`, add the amount to that category's `MonthlyExpenditure` |
| 4 | After the walk, for each category with a budget above 0: `alert80 = 1` if spent is at least 80% of it, `alert100 = 1` if spent is at least the budget. No printing, no logging |

The list is sorted by date, so `monthAdd` always works on the last month or a new one after it. `monthFindOrCreate` fills gap months with 0, which is what Predictor needs.

### addExpense

| Step | Can fail | Does |
|---|---|---|
| 1 | yes | Checks: any pointer NULL or an empty category gives `PARAMETER_NOT_FOUND`; `amount <= 0` gives `INVALID_AMOUNT`; `validateDate(date)` 0 gives `INVALID_DATE` |
| 2 | yes | `catFindOrCreate(&t->categories, category)`. From here use `t->categories.result->CategoryName`, the stored spelling |
| 3 | yes | `createNode(&t->expenses, amount, name, note, date)`. Keep the node: `EL *node = t->expenses.result` |
| 4 | yes | `copyExpense(node, &copy)`. On failure free `node` |
| 5 | yes | `monthAdd(&t->months, date, name, amount)`. On failure free `node` and `copy` |
| 6 | yes | `undoPush(&t->undo, ACT_ADD, copy)`. On failure `monthSubtract` the same values, free `node` and `copy` |
| 7 | no | `insertList(&t->expenses, node)` |
| 8 | no | `changeSpent(t, name, date, +amount)`, which also runs `checkBudget` |
| 9 | no | `logAction("ADD", "#14 Food 250.00 14-11-2026 lunch")` |
| 10 | — | Set `t->expenses.result = node` again (step 8 does not change it, this is for safety), then `return trackerSave(t)` |

A category made in step 2 stays even if a later step fails. It has budget 0 and spending 0, so it does no harm.

### deleteExpense

| Step | Can fail | Does |
|---|---|---|
| 1 | yes | `listUnlink(&t->expenses, id)`. `ID_NOT_FOUND` goes straight back. `EL *node = t->expenses.result` |
| 2 | yes | `undoPush(&t->undo, ACT_DELETE, node)`. On failure `insertList` the node back and return the code |
| 3 | no | `monthSubtract(&t->months, node->date, node->category, node->amount)` |
| 4 | no | `changeSpent(t, node->category, node->date, -node->amount)`. A flag is cleared when spending drops back under its mark |
| 5 | no | `logAction("DELETE", "#14 Food 250.00 14-11-2026")`, then `return trackerSave(t)` |

The node is not freed. It now belongs to the undo stack. Asking "are you sure?" is Utility's job, before this call.

### editExpense

| Step | Can fail | Does |
|---|---|---|
| 1 | yes | The same checks as `addExpense` |
| 2 | yes | `findById(&t->expenses, id)`. `EL *node = t->expenses.result` |
| 3 | yes | `catFindOrCreate` the new category, keep its stored spelling |
| 4 | yes | `copyExpense(node, &copy)`: the old values, for undo |
| 5 | yes | `monthAdd` the **new** date, category and amount. On failure free `copy` |
| 6 | yes | `undoPush(&t->undo, ACT_EDIT, copy)`. On failure `monthSubtract` the new values and free `copy` |
| 7 | no | `monthSubtract` the **old** date, category and amount, then `changeSpent` with minus the old amount |
| 8 | no | If the date changed: `listUnlink(id)`, write the new values into the node, `insertList` it again, so the list stays sorted. If not: write the new values in place |
| 9 | no | `changeSpent` with plus the new amount |
| 10 | no | `logAction("EDIT", "#14 Food 250.00 -> Food 300.00")`, then `return trackerSave(t)` |

The new totals are added in step 5 before the old ones are taken off in step 7. That way the step that can fail comes first.

### undoLast

| Step | Does |
|---|---|
| 1 | `undoPop(&t->undo)`. `STACK_EMPTY` goes straight back. `USTKD *popped = t->undo.result`, `EL *snap = popped->DATA` |
| 2 | Reverse the action, by `popped->type`, using the table below |
| 3 | `free(popped)` in every case |
| 4 | `logAction("UNDO", "ADD #14")`, then `return trackerSave(t)` |

| Type | `snap` is | Reverse it | Free |
|---|---|---|---|
| `ACT_ADD` | A copy of the added expense | `listUnlink(snap->ID)` gives the real node. `monthSubtract` and `changeSpent` minus its amount | The real node and `snap` |
| `ACT_DELETE` | The real node, already out of the list | `insertList(snap)`. `monthAdd` and `changeSpent` plus its amount | Nothing more: the list owns the node again |
| `ACT_EDIT` | A copy with the old values | `findById(snap->ID)` gives the current node. `monthSubtract` and `changeSpent` minus the current values. `monthAdd` the old values. If the date differs: `listUnlink`, `copyValues(node, snap)`, `insertList`; if not: `copyValues` in place. `changeSpent` plus the old amount | `snap` |

Why the `monthAdd` calls here cannot fail: `monthSubtract` never removes a month or a category node, so the nodes they need still exist.

Undo is last in, first out, so an edit made after an add is always undone before that add. There is no redo, and the stack is empty after a restart.

### setBudget

| Step | Does |
|---|---|
| 1 | `catSetBudget(&t->categories, name, amount)`. It rejects a negative amount, creates the category if new, and clears both alert flags |
| 2 | `checkBudget(t, name)`: if spending is already past a mark of the new budget, the user is told now |
| 3 | `logAction("BUDGET", "Food 5000.00")`, then `return trackerSave(t)` |

### checkBudget

| Case | Does |
|---|---|
| `catFind` fails | Return its code |
| Budget is 0 | Both flags 0, return `SUCCESS` |
| Spent is at least the budget, `alert100` is 0 | Print `ALERT: Food is over budget (5200.00 of 5000.00)`, `logAction("ALERT", ...)`, set both flags to 1 |
| Spent is at least 80%, `alert80` is 0 | Print `WARNING: Food has used 82% of its budget (4100.00 of 5000.00)`, log it, set `alert80` to 1 |
| Spent is below the budget | `alert100 = 0` |
| Spent is below 80% | `alert80 = 0` |

Each message appears once. It can appear again only after spending went back under the mark (a delete or an undo) and then over it again.

### checkMonthRollover

Utility calls this before every command.

| Step | Does |
|---|---|
| 1 | `Date now = getTodayDate()`. If it is not a real date, keep the old `today` and return |
| 2 | `t->today = now`, so the day stays right for Predictor |
| 3 | If `sameMonth(now, t->lastSeen)`: return `SUCCESS` |
| 4 | New month: `rebuildTotals(t)`, which resets this month's spending and the flags |
| 5 | `logAction("MONTH", "12-2026 started, spending reset")`, `t->lastSeen = now` |

### drawDashboard

| Block | Shows | From |
|---|---|---|
| Title | `===== DASHBOARD =====` and today as DD-MM-YYYY | `dateToText(t->today, ...)` |
| This month | Spent so far | `monthFind(&t->months, today.m, today.y)`, then `MonthExpense`; 0 if `MONTH_NOT_FOUND` |
| | Projected month end | `projectMonthEnd`. On `NOT_ENOUGH_DATA` print `shown from day 5` |
| | Next month's forecast | `forecastNextMonth`. On `NOT_ENOUGH_DATA` print `no finished month yet` |
| Categories | One row each: name, spent, budget, % used, and a bar of `TRACK_BAR` characters (`#` for used, `.` for left, full when over) | A walk over `t->categories`. A category with no budget shows only its spending |
| Activity | The last `TRACK_LOG_SHOW` log lines | `logPrintLast(TRACK_LOG_SHOW)` |
| Undo | `Undo available: 3` | `t->undo.count` |

Row style like the other files: `| CATEGORY - Food | SPENT - 4100.00 | BUDGET - 5000.00 | USED - 82% | [################....] | `.

### trackerSave and trackerFree

| Function | Does |
|---|---|
| `trackerSave` | `SaveExpenses(EXPENSE_FILE, &t->expenses)`, then `SaveBudgets(BUDGET_FILE, &t->categories)`. Returns the first code that is not `SUCCESS` |
| `trackerFree` | `trackerSave` and remember its code. Then `undoClear`, `listFree`, `catFree`, `monthFree`. Return the remembered code |

No node is freed twice: a deleted expense is only in the undo stack, and `undoClear` frees it there; every other expense is only in the list.

## 6. Who owns each node

| Node | Owner | Freed by |
|---|---|---|
| An expense in the list | `t->expenses` | `listFree`, or `undoLast` when an add is undone |
| An expense deleted this run | The undo stack (`DATA` of an `ACT_DELETE`) | `undoClear`, unless undo puts it back in the list |
| A snapshot copy (`ACT_ADD`, `ACT_EDIT`) | The undo stack | `undoLast` after using it, or `undoClear` |
| A stack node (`USTKD`) | The undo stack, then `undoLast` after `undoPop` | `undoLast` or `undoClear` |
| Category and month nodes | `t->categories`, `t->months` | `catFree`, `monthFree` |

## 7. Who calls what

| Utility command | Tracker call |
|---|---|
| Before every command | `checkMonthRollover` |
| `add` | `addExpense`, then read `t->expenses.result` to show the new row |
| `del`, `edit` | `findById(&t->expenses, id)` to show the row, then `deleteExpense` or `editExpense` |
| `undo` | `undoLast` |
| `budget` | `setBudget` |
| `dash` | `drawDashboard` |
| `list`, `filter`, `search`, `cats`, `months`, `predict`, `log` | No Tracker function. Utility calls the list's own print function with `&t->expenses`, `&t->categories` or `&t->months`. These only read |
| `main.c` | `trackerInit` at the start, `trackerFree` at the end |

## 8. Watch-outs

| Problem | Rule |
|---|---|
| `if(addExpense(...))` | `SUCCESS` is 0. Write `== SUCCESS` or `!= SUCCESS` |
| Using `t->expenses.result` late | Read it right after the call. The next `findById`, `createNode` or `listUnlink` replaces it |
| Freeing a deleted node | Never. The undo stack owns it |
| Subtracting an expense of last month from this month's spending | Always go through `changeSpent`, which checks the month |
| `monthSubtract` returning `MONTH_NOT_FOUND` or `CATEGORY_NOT_FOUND` | It means the totals were already out of step. It cannot happen if every change goes through Tracker. Ignore the code, do not stop the action |
| Tracker printing | Only `checkBudget` (alerts) and `drawDashboard` print. Every other message is Utility's |
| Tests writing over real data | The paths are relative, so run tests from a scratchpad folder that has its own `data/` folder |

## 9. Tests (in the scratchpad, in a folder with its own `data/`)

| Test | Expect |
|---|---|
| `trackerInit` with no files | Empty lists, `bad` 0, `nextId` 1 |
| Add 2 expenses this month and 1 last month | 2 month nodes with the right totals. Category spending counts only this month's two. Both CSV files written. 3 `ADD` lines in the log |
| `add 250 food` when `Food` exists | Stored as `Food`, 1 category |
| Amount 0, date 31-02-2026, NULL category | `INVALID_AMOUNT`, `INVALID_DATE`, `PARAMETER_NOT_FOUND`. Nothing changed, nothing logged |
| Budget Food 1000, then add 850, 50, 200 | Warning once at 850, nothing at 900, alert once at 1100 |
| Delete the 200 | Month total and spending down by 200. `alert100` back to 0 |
| Undo the delete, undo an add | The expense is back with the same ID; then the added one is gone. Totals match each time |
| Edit: amount only; then date into last month | Same ID. Totals move by the difference. After the date edit the node is in its sorted place and both months changed |
| Undo each edit | Old values, old place, old totals |
| Undo on an empty stack | `STACK_EMPTY` |
| `trackerFree`, then `trackerInit` again | Same expenses, same month totals, same spending. No alert printed again, flags still set |
| Set `t->lastSeen` to last month, call `checkMonthRollover` | Spending recomputed for this month, a `MONTH` log line, `lastSeen` is today |
| Make `data/` unwritable (rename it), then add | `FILE_ERROR`, and the expense is still in the list |
| `drawDashboard` on empty and on full data | Every block prints, no crash |

Build the test with every `src/*.c` except `Input.c`, `Utility.c` and `main.c`, plus `-lm`.

## 10. Build order

1. `Tracker.h` from section 3.
2. `trackerInit`, `rebuildTotals`, `trackerSave`, `trackerFree`. Test: start, stop, start again.
3. The helpers, then `addExpense`. With Input and the first Utility commands this is the first runnable program.
4. `checkBudget`, `setBudget`.
5. `deleteExpense`, then `undoLast` for `ACT_ADD` and `ACT_DELETE`.
6. `editExpense`, then `undoLast` for `ACT_EDIT`.
7. `checkMonthRollover`.
8. `drawDashboard`.

Not covered: redo, saving the undo stack across a restart, and a limit on the stack's size.

## 11. As written (14-11-2026)

`Tracker.h` is 81 lines and `Tracker.c` 589, 0 warnings. No other file was changed. Everything in sections 3 to 7 is as planned, except:

| Plan | As written | Why |
|---|---|---|
| `changeSpent` changes the spending and calls `checkBudget` | It only changes the number. Each function calls `checkBudget` once at the end, and an edit also checks the old category if it changed | **Bug found in testing:** an edit takes the old amount off, then adds the new one. A check between the two cleared the flag, so the same warning printed again |
| `trackerSave` returns the first failure | It tries both saves, even if the first fails, then returns the first failure | A failed `expenses.csv` should not stop `budgets.csv` being saved |
| (not said) | A static `freeAll` frees the four structures. `trackerInit` uses it on failure, and `trackerFree` uses it after saving | One place that frees, so a failed start never saves a half-loaded list |
| Spending below 0 becomes 0 | Below 0.005 becomes 0 | Subtracting doubles can leave 0.0000001 |
| `trackerInit` zeroes the struct | `memset`, then `nextId = 1` and `nextPosition = 1` | The same start as an empty `EP` |

Tests (scratchpad folder `trk`, with its own `data/`):
- `t_tracker.c` covers every row of section 9, plus:
  - bad adds, which change nothing and log nothing;
  - `food` stored as `Food`;
  - warning once at 85%, alert once at 110%;
  - delete clears the alert, and undo of the delete shows it again;
  - edit of the amount, then an edit to last month with a new category, then undo of both;
  - undo until empty;
  - restart with the same totals and no alert printed again;
  - rollover with wrong spending set by hand;
  - save failing with the folder renamed;
  - 2 damaged lines counted;
  - dashboard on full and empty data.
- All checks passed.
- The test is linked with `-Wl,--wrap=malloc,--wrap=free` to count allocations. After every `trackerFree` the count is back to where it was when `main` started.
- `t_dbg.c` records every address: the only unknown frees come from MinGW's own start-up code (`_setargv`), none from the project.
