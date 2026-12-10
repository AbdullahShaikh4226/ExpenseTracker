# Storage implementation

Files: `include/Storage.h` and `src/Storage.c`, done and tested on 13-11-2026.
- Abdullah wrote `Storage.h` and started `LoadExpenses`.
- Claude fixed the header, finished `LoadExpenses` keeping Abdullah's names (`maxID`, `lineNo`), and wrote the 4 helpers and the other 3 functions.
- The code was then rewritten in the same plain style as the other files: `while` walks, `strchr` splitting like `logPrintLast`, and a local bad-line counter.

Depends on:
- `Errors.h`.
- `ExpenseList.h`, which brings in `Date.h`, for `parseDate` and `dateToText`.
- `CategoryList.h`, for `catSetBudget`.
- `<stdio.h>` and `<string.h>`, used only in the `.c` file.

## What it is

Storage moves data between memory and the two CSV files in `data/`. It keeps no data and has no struct. It only fills and reads the expense and category lists. Tracker's `rebuildTotals` fills the month totals, this month's spending and the alert flags after loading.

Real-life picture: a shop with a paper ledger and a whiteboard.
- **Load:** in the morning you copy the ledger onto the whiteboard.
- **Save:** after each sale you copy the whiteboard onto a fresh sheet, and only then throw the old sheet away. If the pen dies halfway, the old sheet is still whole. That is the `.tmp` file.

## The files

| File | Header | Example row | Rules |
|---|---|---|---|
| `data/expenses.csv` | `id,date,category,amount,note` | `7,13-11-2026,Food,250.00,lunch; office` | Date as DD-MM-YYYY and amount with 2 decimals. The note is the last column, so a comma inside it survives. Rows are oldest first. An empty note ends the row with `,` |
| `data/budgets.csv` | `category,budget` | `Food,5000.00` | Every category is saved, including those with budget 0, in list order. Loading creates them in the same order, so the menu numbers (`CategoryID = count + 1`) stay the same |

## Storage.h

| Item | Value or returns |
|---|---|
| `EXPENSE_FILE`, `BUDGET_FILE` | `"data/expenses.csv"`, `"data/budgets.csv"` |
| `EXPENSE_HEADER`, `BUDGET_HEADER` | The first line of each file. Save writes it, and load skips it when it is line 1 |
| `STORE_LINE` | 256. A real row is about 126 characters long |
| `int LoadExpenses(const char* path, EP* list, int *bad)` | `SUCCESS` (also when the file is missing, because that is a first run), `PARAMETER_NOT_FOUND`, `MEM_ALLOCATION_FAIL`. `*bad` = the number of rows skipped |
| `int SaveExpenses(const char* path, const EP* list)` | `SUCCESS`, `PARAMETER_NOT_FOUND`, `FILE_ERROR` |
| `int LoadBudgets(const char* path, CP *cats, int *bad)` | The same as `LoadExpenses` |
| `int SaveBudgets(const char* path, const CP *cats)` | The same as `SaveExpenses` |

Every function takes `path`, so tests can use their own files without touching the real data.

## Static helpers

| Helper | Does |
|---|---|
| `getRow(f, buf, size, &tooLong)` | Reads one line with `fgets`, then removes `\r\n` with `strcspn`. If there is no `'\n'` and the file is not over, the line was too long: `tooLong` is set to 1 and the rest of the line is read away with `fgetc`. Returns 1 for a line, 0 at the end of the file |
| `parseExpenseRow(line, &id, &date, cat, &amount, note)` | Cuts the line at its first 4 commas with `strchr`, putting a `'\0'` at each one. Checks the ID with `sscanf "%d%n"`, which must read the whole column and give a number above 0. Checks the date with `parseDate`, the category for 1 to 23 characters, and the amount with `sscanf "%lf%n"`, which must read the whole column and give a number above 0. The note is the rest of the line, cut at 63 characters. Returns 1 for a good row, 0 for a bad one |
| `parseBudgetRow(line, name, &budget)` | Cuts the line at its one comma. The name must be 1 to 23 characters. The budget must be a number with nothing after it, 0 or more |
| `replaceFile(tmp, path)` | Calls `remove(path)` (a failure is fine, because on the first save there is no file yet), then `rename(tmp, path)`. On Windows, `rename` fails if the target file already exists. If `rename` fails, the `.tmp` file is kept and it returns `FILE_ERROR` |

## Functions

| Function | Steps |
|---|---|
| `LoadExpenses` | 1. Check for NULL, set `*bad = 0`, and raise `nextId` to at least 1.<br>2. Open the file. If `fopen` returns NULL, this is the first run: return `SUCCESS`.<br>3. For each row:<br>&nbsp;&nbsp;• a row that is too long or bad adds 1 to `badLines`;<br>&nbsp;&nbsp;• blank rows and the line-1 header are skipped;<br>&nbsp;&nbsp;• a good row goes through `createNode`, the file's ID replaces the new one, then `insertList`.<br>4. At the end, set `nextId = maxID + 1` if `nextId` is too small.<br>5. A failure from `createNode` closes the file and returns its code. |
| `SaveExpenses` | 1. Build the temp name with `snprintf(tmp, "%s.tmp", path)` and open it with `"w"`.<br>2. Write the header, then walk HEAD to TAIL and write one row per node, with the date from `dateToText`.<br>3. If `ferror` or `fclose` reports a failure, remove the `.tmp` and return `FILE_ERROR`. The old file is untouched.<br>4. Otherwise call `replaceFile`. |
| `LoadBudgets` | The same loop as `LoadExpenses`. Each good row goes to `catSetBudget`, which finds or creates the category. If a name appears twice, the last row wins |
| `SaveBudgets` | The same as `SaveExpenses`, with one `name,budget` row per category |

The file is already sorted, so `insertList` always adds at TAIL and the whole load is O(n). A file someone sorted by hand still loads, only more slowly.

## How Tracker uses it

| When | Calls |
|---|---|
| Start (`trackerInit`) | `LoadBudgets(BUDGET_FILE)`, then `LoadExpenses(EXPENSE_FILE)`, then `rebuildTotals`. If `bad` is above 0, print "Skipped N damaged lines" |
| After add, delete, edit, undo or `setBudget` | Both saves. A new category created by `addExpense` must also reach `budgets.csv` |
| Exit | Both saves, then `trackerFree` |
| A save returns `FILE_ERROR` | Print a warning and keep running. The data is still in memory |

`rebuildTotals` belongs to Tracker. It walks the list once:
- `catFindOrCreate`, and add the amount to `MonthlyExpenditure` only for this month's expenses;
- `monthAdd`;
- set `alert80` and `alert100` without logging them, so a restart does not log the same alert again.

## Watch-outs

- **Paths are relative.** Run the program from the project folder.
- **Excel locks the file.** If `expenses.csv` is open in Excel, the save fails. Never save the file from Excel.
- **A comma in a category breaks the row.** Input's `cleanText` must replace commas with `;` first.
- **`%.2f` rounds to 2 decimals.** Input should accept no more than 2 decimals.
- **`EP list = {0}` starts `nextId` at 0.** Load raises it to 1, because a row with ID 0 is rejected as bad.
- **Not handled:**
  - duplicate IDs (only a hand edit can cause them);
  - automatically recovering a `.tmp` left by a crash between `remove` and `rename`;
  - `inf` and `nan` as amounts.

## Tests (scratchpad `stt2\t_store.c`, all passed 13-11-2026)

| Test | Expect |
|---|---|
| Save 3 expenses twice, then load into a fresh list | Same IDs, dates, amounts, categories and notes (including `lunch, office` and an empty note). `nextId` is 4 |
| Missing file; a file with only the header | `SUCCESS`, an empty list, bad 0 |
| 9 damaged rows mixed with 3 good ones, with CRLF line endings, rows out of order, and IDs 3, 9, 4.<br>The damaged rows: `abc`; ID `7x`; date 31-02-2026; empty category; amount -5; no 4th comma; ID 0; a 300-character line; a 26-letter category | bad 9, count 3, sorted by date, `nextId` 10 |
| Budgets Food 5000, Rent 0, Gym 1500.25 | Same values and order, menu numbers 1 to 3 |
| `Food,-5`, `Rent,50abc`, `Gym`, `Gym,5,x`, then `Food,700` | bad 4, Food 700 |
| Save into a folder that does not exist; NULL parameters | `FILE_ERROR`; `PARAMETER_NOT_FOUND` |
| Any save | No `.tmp` file left behind |

Build the test with `t_store.c src/Storage.c src/ExpenseList.c src/CategoryList.c src/Date.c`.
