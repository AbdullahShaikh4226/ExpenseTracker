# Expense Tracker — Project Status

Snapshot taken on 17-11-2026. Read this first in a new session, then open the files it names.

## 0. How to resume

1. Read this whole file.
2. Recompile every file (section 3) to confirm the status below still holds.
3. Re-read any source file before checking or editing it. Abdullah edits files between messages.
4. Next work: section 9, step 2.

## 1. What the project is

- DSA project 54: a console Expense Tracker in plain C11, built on hand-made linked lists.
- Abdullah writes most of the code himself. Claude checks it, fixes it when asked, and explains how to build each function.
- Project root: `C:\Users\abdul\programingcodes\DSA proj\ExpenseTracker` (not a git repo).
- Companion guide (artifact, version 23, updated 15-11-2026): https://claude.ai/artifact/QnRCYYsgzEjnbaUd5vRJE2
  - It has a Guide tab (every module, its functions and status) and a Mistakes tab.
  - The Mistakes tab logs 161 mistakes: 31 fixed by Abdullah himself, 120 fixed after review, 10 still open. (The rows under the open table count 119 "After review"; the tally has been 1 higher since before version 9.)
  - Its latest local source file: `C:\Users\abdul\AppData\Local\Temp\claude\f12493d95ea0c355\30c80235-e608-4b39-b5b5-54efecc4fe0e\scratchpad\expense-tracker-files.html`. The scratchpad path changes between sessions, so if it is gone, use the Artifact `read` action on the URL and build from the file it saves.
  - Publishing it with `edits` is refused by a hook. Edit the file with the Edit tool, then publish without `edits`.
  - The artifact is current as of 06-11-2026: UndoStack 4/4 done, the UndoStack section uses the real names (`USTK`, `USTKD`, `DATA`, `undoStackEmpty`), and the Mistakes tab has every UndoStack.h, Errors.h and UndoStack.c mistake.
  - Update scripts used for version 9 (scratchpad): `upd9.py`. Backups: `v8-backup.html` to `v11-backup.html`. Version 12 script: `upd12.py`. Version 13 (Predictor plan, 4 diagrams): `splice13.py` and `pred_section.html`, backup `v12-backup.html`. Version 14 (Predictor and Date extras done): `upd14.py`, backup `v13-backup.html`. Version 15 (Storage done, 8 Storage mistakes logged): `upd15.py`, backup `v14-backup.html`. Version 16 (Utility command prompt plan, before/after diagrams, main.c section rewritten, Utility added to the map): `upd16.py`, backup `v15-backup.html`. Version 17 (Input done): `upd17.py` (it also updates `input.md` and this file), backup `v16-backup.html`. Version 18 (Tracker and Utility done): `upd18.py` (also `tracker.md`, `utility.md`, this file), backup `v17-backup.html`. Version 19 (main.c done): `upd19.py` (also `main.md`, this file), backup `v18-backup.html`. Version 20 (rebuild note, build commands list every module): `upd20.py`, backup `v19-backup.html`. Version 21 (`.o` files deleted, warning box replaced): `upd21.py`, backup `v20-backup.html`. Version 22 (README done): `upd22.py`, backup `v21-backup.html`. Version 23 (demo data): `upd23.py`, backup `v22-backup.html`.
  - Version 10 added a full ActivityLog queue plan with 3 diagrams. Version 11 replaced it with the CSV-log plan (2 diagrams: the file, and the ring of rows for the last k lines), and logged the 5 `ActivityLog.h` struct mistakes.

## 2. How Abdullah wants Claude to work

| Request | What to do |
|---|---|
| "check", "tell me what's missing" | Report only. Do not edit files. |
| "fix", "make the changes" | Edit the files. Mark every changed line with `// CHANGED: <why>`. (On 17-11-2026 he had 80% of the old CHANGED comments removed; new fixes still get the marker.) |
| "do the implementation" of a function he started | Finish his draft and keep his variable names. Mark changes with `// CHANGED`. |
| "do not give me any code", "implementation plan" | Explain in prose and tables only. |
| "I will write the other functions" | Do not write them. Fix only what exists. |
| "only make changes in the header files", "don't write prototypes" | Touch only what he named. |
| "compile before changing" | Compile and run a scratchpad test first, report what worked and what failed, then fix and retest. |
| He is confused | Use real-life examples. |

- Keep his semantics unless a change is really required. Make only the necessary changes. Keep his print formats and messages.
- Tests go in the scratchpad, never in the project.
- Functions return error codes, never NULL.
- Dates show as DD-MM-YYYY (months as MM-YYYY).
- Reply voice: terse (caveman mode is on in his setup).
- He pushes back when a suggestion is not needed (e.g. `if(undoStackEmpty(s)) == 1` was reverted). Accept it when he is right.
- He asked (05-11-2026) about a global stack instead of the `USTK*` parameter. Answer given: keep the parameter, declare `USTK undo = {0};` in `main` and pass `&undo`.

## 3. Build

```
gcc -std=c11 -Wall -Wextra -Iinclude -c src/<file>.c -o /dev/null
```

- Any build that compiles `MonthList.c` must also compile `CategoryList.c`, because `strEqualIgnoreCase` lives there.
- Planned full build: `gcc -std=c11 -Wall -Wextra -g -Iinclude src/*.c -o build/tracker.exe -lm` (`-lm` for Predictor's math.h).
- `main.c` exists (14-11-2026). `build/` was created; `build/tracker.exe` is the program. Run it from the project folder: `build\tracker.exe`.
- `-fsanitize=undefined` and valgrind are not available on this MinGW, so leak checks are by reading the code.
- Compile result on 14-11-2026 (last checked 21:57):
  - `Date.c`, `ExpenseList.c`, `CategoryList.c`, `MonthList.c`, `UndoStack.c`, `ActivityLog.c`, `Predictor.c`, `Storage.c`, `Input.c`, `Tracker.c`, `Utility.c`, `main.c`: 0 warnings each. The full build makes `build/tracker.exe` (rebuilt clean 14-11-2026 21:57, 184,802 bytes, gcc 6.3.0 MinGW).
  - Tests build (once `tests/tests.c` exists): `gcc -std=c11 -Wall -Wextra -g -Iinclude tests/tests.c` plus every `src/*.c` except `main.c`, `-o build/tests.exe -lm`.
  - `include/stack.h` does not compile. Nothing includes it, so it can be deleted.
- Code size: 4,307 lines and 16,943 words across `include/*.h` and `src/*.c`.

## 4. Current file tree

```
ExpenseTracker/
├── PROJECT_STATUS.md           this file
├── README.md                   done 14-11-2026: features, build, commands, diagrams of every structure, complexity
├── ExpenseTracker_Project_Report.docx   project report (Word, 103 pages), made 16/17-11-2026
├── include/
│   ├── Errors.h                done
│   ├── Date.h                  done
│   ├── ExpenseList.h           done
│   ├── CategoryList.h          done
│   ├── MonthList.h             done
│   ├── UndoStack.h             done (undoPop comment still wrong)
│   ├── ActivityLog.h           done (CSV log; line 6 comment about time.h is stale)
│   ├── Predictor.h             done
│   ├── Storage.h               done (Abdullah's, fixed 13-11-2026)
│   ├── Input.h                 done (written by Claude 14-11-2026)
│   ├── Tracker.h               done (written by Claude 14-11-2026)
│   ├── Utility.h               done (written by Claude 14-11-2026)
├── src/
│   ├── Date.c                  done
│   ├── ExpenseList.c           done
│   ├── CategoryList.c          done
│   ├── MonthList.c             done
│   ├── UndoStack.c             done
│   ├── ActivityLog.c           done
│   ├── Predictor.c             done (written by Claude from the plan)
│   ├── Storage.c               done (Abdullah's LoadExpenses start, rest by Claude)
│   ├── Input.c                 done (written by Claude from input.md)
│   ├── Tracker.c               done (written by Claude from tracker.md)
│   ├── Utility.c               done (written by Claude from utility.md)
│   └── main.c                  done (written by Claude from main.md): trackerInit, utilityRun, trackerFree
├── build/                      tracker.exe (made 14-11-2026, not submitted)
├── data/                       demo data (15-11-2026): expenses.csv 156 rows, budgets.csv 8 categories, activity.csv 200 lines
└── implementations markdown/   Abdullah's notes, not compiled
    ├── categoryList.md
    ├── csv making.md           first CSV save/load plan, replaced by storage.md
    ├── date implementation.md
    ├── activityLog.md          ActivityLog CSV-log plan: file format, logPush, logPrintLast ring, tests
    ├── expenseList.md
    ├── input.md                Input plan and, in section 10, what was written and tested
    ├── main.md                 main.c plan; section 9 = as written and tested
    ├── predictor.md            Predictor as written: helpers, the 8 functions, tests
    ├── storage.md              Storage as written: file format, helpers, the 4 functions, Tracker use, tests
    ├── tracker.md              Tracker plan; section 11 = as written and tested
    ├── utility.md              Utility plan; section 12 = as written and tested
    └── undoStack.md            UndoStack plan: types, ownership, the 4 functions, undo per action, tests
```

## 5. Conventions used in every file

- **Status codes:** every function returns `SUCCESS` (0) or an error code from `Errors.h`.
- **Yes/no functions return 1/0 instead:** `isLeapYear`, `validateDate`, `parseDate`, `strEqualIgnoreCase`, `undoStackEmpty`. For these, plain `if(func())` is fine.
- **Trap:** `if(func())` is true on failure, because SUCCESS is 0. Always write `== SUCCESS` or `!= SUCCESS`.
- **Nodes come back through `result`:** a function that finds or makes a node puts it in the list struct's `result` field. It sets `result = NULL` first, so a failed call never leaves an old node there.
- **Output parameters:** write to `*out`, not `out`.
- **Lists are passed by pointer** (`EP *`, `CP *`, `MP *`, `USTK *`). Read-only functions take `const`.
- **Text copy:** `snprintf(dst, sizeof dst, "%s", src)`.
- **Free loop:** save `NEXT` before `free`, then reset the list struct to empty (HEAD, TAIL, count, result).
- **Walks:** one pointer per node type. Months use `ML*`, categories use `MC*`. Never move `HEAD` itself.
- **Print style:** `| LABEL - value | LABEL - value | \n` rows, amounts as `%.2f`.
- **Headers:** include guard, structs and prototypes only; bodies in `.c`.
- **Ownership:** one owner per node. A node unlinked for undo belongs to the undo stack, not the list.
- **Only Tracker changes more than one structure.** Only Input reads the keyboard. Only Utility reads commands and prints error text. Only Date knows the date format.

## 6. Error codes — `include/Errors.h`

| Code | Value | Meaning |
|---|---|---|
| SUCCESS | 0 | |
| MEM_ALLOCATION_FAIL | 100 | malloc returned NULL |
| PARAMETER_NOT_FOUND | 101 | a required pointer was NULL |
| ID_NOT_FOUND | 102 | no expense has this ID |
| CATEGORY_NOT_FOUND | 103 | no category has this name or number |
| INVALID_AMOUNT | 104 | amount below 0 |
| MONTH_NOT_FOUND | 105 | no node for this month and year |
| INVALID_DATE | 106 | month outside 1–12 or year outside 1900–2100 |
| STACK_EMPTY | 107 | `undoPop` on an empty stack |
| FILE_ERROR | 108 | `fopen` failed, usually the `data` folder is missing (added 06-11-2026 for ActivityLog) |
| INVALID_NUMBER | 109 | a count below 0, e.g. `logPrintLast(-1)` (added by Abdullah 06-11-2026) |
| NOT_ENOUGH_DATA | 110 | Predictor: too few finished months, before day 5, or no expenses (added 13-11-2026) |
| UNKNOWN_COMMAND | 111 | Utility: unknown first word, or `man` of a missing command (added 14-11-2026, marked `// CHANGED FABLE`) |
| END_OF_INPUT | 112 | Input: the input has ended (Ctrl+Z), nothing more to read (added 14-11-2026, marked `// CHANGED FABLE`) |

05-11-2026: the duplicate `MONTH_NOT_FOUND` / `INVALID_DATE` pair was removed. `STACK_FULL` (a linked stack has no limit) and `MEMORY_LEAK` (a program cannot detect its own leak) were removed.

## 7. Module status

| Module | Files | Status |
|---|---|---|
| Errors | `include/Errors.h` | Done |
| Date | `include/Date.h`, `src/Date.c` | Done, 9/9 (3 extras added 13-11-2026) |
| ExpenseList | `include/ExpenseList.h`, `src/ExpenseList.c` | Done, 12/12 |
| CategoryList | `include/CategoryList.h`, `src/CategoryList.c` | Done, 8/8 |
| MonthList | `include/MonthList.h`, `src/MonthList.c` | Done, 8/8 (finished 04-11-2026) |
| UndoStack | `include/UndoStack.h`, `src/UndoStack.c` | Done, 4/4 (finished 06-11-2026). `stack.h` still to delete |
| ActivityLog | `include/ActivityLog.h`, `src/ActivityLog.c` | Done, 2/2 (finished 06-11-2026). Needs a `data/` folder in the project |
| Predictor | `include/Predictor.h`, `src/Predictor.c` | Done, 8/8 (13-11-2026). Not called yet: menu 8 and `drawDashboard` |
| Storage | `include/Storage.h`, `src/Storage.c` | Done, 4/4 (13-11-2026). Not called yet: `trackerInit`, `rebuildTotals`, saves after each change |
| Input | `include/Input.h`, `src/Input.c` | Done, 9/9 (14-11-2026). Not called yet: Utility is its only caller |
| Tracker | `include/Tracker.h`, `src/Tracker.c` | Done, 12/12 (14-11-2026) |
| Utility | `include/Utility.h`, `src/Utility.c` | Done, 5 public functions, 19 commands (14-11-2026) |
| main.c | `src/main.c` | Done (14-11-2026). The program builds and runs |
| README.md | `README.md` | Done (14-11-2026) |
| Demo data | `data/*.csv` | Done (15-11-2026), replaces the planned `sample.csv` |
| tests/tests.c | — | Not started |

### 7.1 Date — done

```c
typedef struct Date { int d, m, y; } Date;
```

| Function | Behaviour |
|---|---|
| `int dateKey(Date d)` | `y*10000 + m*100 + d`, for comparing dates |
| `Date getTodayDate(void)` | today from `time`/`localtime`; `{0,0,0}` on failure |
| `int isLeapYear(Date d)` | 1/0 |
| `int daysInMonth(Date d)` | 28/29/30/31; no guard for month 0 or 13 (harmless, validateDate rejects them) |
| `int validateDate(Date d)` | 1/0; day 1..daysInMonth, month 1–12, year 1900–2100 |
| `int parseDate(const char *text, Date *out)` | 1/0; parses `DD-MM-YYYY`, rejects trailing junk, fills `*out` only when valid |

| `int daysBetween(Date a, Date b)` | whole days from a to b, negative if b is earlier; built on `static dayNumber` (days since 01-01-1900) |
| `int weekday(Date d)` | 0 = Sunday to 6; `(dayNumber + 1) % 7` because 01-01-1900 was a Monday |
| `int dateToText(Date d, char *out, int size)` | DD-MM-YYYY via `snprintf`; `PARAMETER_NOT_FOUND` if `out` NULL or `size` < 11. `Date.c` now includes `Errors.h` |

The 3 extras were written by Claude on 13-11-2026 (marked `// CHANGED`). `dayNumber` assumes a valid date; a year before 1900 gives a wrong number, not an error.
The comments in `Date.h` on `getTodayDate`, `validateDate` and `parseDate` are out of date.

### 7.2 ExpenseList — done (doubly linked, sorted by date)

```c
typedef struct ExpenseList {
    int ID; double amount;
    struct ExpenseList *NEXT, *PREV;
    char category[24]; char note[64];
    Date date; int Position;
} ExpenseList, EL;

typedef struct ExpensePointer {
    EL *HEAD, *TAIL; int count;
    int nextId;        // start at 1
    int nextPosition;
    EL *result;
} EP;
```

Oldest at HEAD, newest at TAIL.

| Function | Behaviour |
|---|---|
| `createNode(EP*, amount, category, note, date)` | mallocs an unlinked node, assigns `nextId++`, `result` = node |
| `insertList(EP*, EL*)` | sorted insert: empty list / at TAIL (same date or newer) / walk from HEAD |
| `listUnlink(EP*, int ID)` | removes without freeing, fixes HEAD/TAIL/count, `result` = node (kept for undo) |
| `findById(EP*, int id)` | `result` = node or `ID_NOT_FOUND` |
| `findPosition(const EP*, int id, int *out)` | `*out` = place in list (1 = HEAD), counted during the walk |
| `printForward(const EP*)` | `HEADER <=> 10.00 <=> ... NULL` |
| `printBackward(const EP*)` | from TAIL along PREV: `TAIL <=> ... NULL` |
| `filterCategory(const EP*, category)` | prints matching rows; still uses case-sensitive `strcmp` |
| `filterRange(const EP*, Date start, Date end)` | both ends included; stops once past `end` |
| `filterAmount(const EP*, min, max)` | `min <= amount <= max` |
| `searchNote(const EP*, word)` | `strstr`, still case-sensitive |
| `listFree(EP*)` | frees all, resets to empty |

Open in this module:
- `filterCategory` should use `strEqualIgnoreCase`.
- `searchNote` should compare lower-cased copies.
- `Position` and `nextPosition` are now unused, because findPosition counts during the walk. They can be removed.
- The empty-list comment in `ExpenseList.h` still says `{NULL, NULL, 0, 1}`; with the new fields the safe form is `EP list = {0}; list.nextId = 1;`.
- `listUnlink` keeps old commented-out code after its `return`.
- `filterRange`, `filterAmount` and `searchNote` print dates as `d/m/y`, not DD-MM-YYYY.

### 7.3 CategoryList — done (singly linked, append at end)

```c
typedef struct CategoryList {
    int CategoryID; char CategoryName[24];
    double MonthlyBudget, MonthlyExpenditure;
    int alert80, alert100;
    struct CategoryList* NEXT;
} CL;
typedef struct CategoryPointer { CL *HEAD; int count; CL* result; } CP;   // empty: CP list = {0};
```

| Function | Behaviour |
|---|---|
| `strEqualIgnoreCase(a, b)` | 1/0, `tolower` per character, both must end together |
| `catFind(CP*, name)` | `result` = match or `CATEGORY_NOT_FOUND` |
| `catFindOrCreate(CP*, name)` | finds, or appends with budget 0; `CategoryID = count + 1` (menu number) |
| `catSetBudget(CP*, name, amount)` | rejects `amount < 0` first; sets budget, clears both alerts |
| `catGetByIndex(CP*, i)` | `result` = node number i, counting from 1 |
| `catPrint(const CP*)` | numbered list: spent, budget, % used, or "no budget" |
| `catResetMonth(CP*)` | spent and alerts back to 0, budgets kept |
| `catFree(CP*)` | frees all, resets |

Notes:
- Changing `MonthlyExpenditure` and raising alerts are Tracker's job, not this module's.
- The alert flags are not saved, so Storage or Tracker must recompute them after a restart.

### 7.4 MonthList — done (list of lists)

```c
typedef struct MonthCategory { char CategoryName[24]; double CategoryExpense; struct MonthCategory* NEXT; } MC;
typedef struct MonthList { int m, y; double MonthExpense; MC* cats; struct MonthList* NEXT; } ML;
typedef struct MonthPointer { ML* HEAD; ML* TAIL; int count; ML* result; } MP;   // empty: MP list = {0};
```

Design:
- The outer list holds months, oldest first, with no gaps. Missing months are filled with zero-expense nodes.
- Each month has an inner category-total list. It is unsorted; new categories go at the front.
- `monthKey = y*100 + m`. Stepping forward wraps Dec to Jan of y+1; stepping back wraps Jan to Dec of y-1.
- Rule: each month's `MonthExpense` equals the sum of its `CategoryExpense` values.
- Find everything first, then change both totals. A total that drops below 0 is clamped to 0.
- MonthList is never saved. Tracker rebuilds it after loading with one `monthAdd` per expense.
- `MonthList.c` includes `CategoryList.h` only for `strEqualIgnoreCase`.

| Function | Behaviour |
|---|---|
| `monthKey(m, y)` | `y*100 + m`; a key, not a status code |
| `monthFind(MP*, m, y)` | clears `result`, walks from HEAD; `result` = month or `MONTH_NOT_FOUND`; never creates |
| `monthFindOrCreate(MP*, m, y)` | `INVALID_DATE` check; found → SUCCESS; empty list → one node; after TAIL → append each missing month; before HEAD → prepend each missing month; `result` = target month; malloc failure mid-loop returns `MEM_ALLOCATION_FAIL` with the list still valid |
| `monthAdd(MP*, Date, category, amount)` | NULL → 101, `amount < 0` → 104; adds to an existing category, or prepends a new MC; updates both totals; passes up monthFindOrCreate's error code |
| `monthSubtract(MP*, Date, category, amount)` | month must exist (`monthFind`, never creates); subtracts from both totals, clamps each at 0; `CATEGORY_NOT_FOUND` if the category is missing |
| `monthCategoryTotal(const ML*, category, double *out)` | `*out` = total, 0 if the category is absent; returns SUCCESS; NULL → 101 |
| `monthPrint(const MP*)` | NULL → 101; empty → `-NO MONTHS ADDED YET-`; one row per month, then one row per category; gap month prints `None` / `No Expense Listed` |
| `monthFree(MP*)` | NULL → 101; for each month frees its MC chain then the month (saving NEXT first); resets HEAD, TAIL, count, result; safe to call twice; list is reusable afterwards |

`monthPrint` output for Oct 2026 (Rent, Food), a gap month, then Jan 2027:

```
| MONTH - 10-2026 | MONTH EXPENSE - 4200.00 | 
| CATEGORY - Food | CATEGORY EXPENSE - 3000.00 | 
| CATEGORY - Rent | CATEGORY EXPENSE - 1200.00 | 
| MONTH - 11-2026 | MONTH EXPENSE - 0.00 | 
| CATEGORY - None | CATEGORY EXPENSE - No Expense Listed | 
| MONTH - 01-2027 | MONTH EXPENSE - 500.00 | 
| CATEGORY - Travel | CATEGORY EXPENSE - 500.00 | 
```

Categories print newest first, because `monthAdd` prepends.

Leftovers in `MonthList.c` (all harmless):
- `CategoryList.h` is included twice (lines 2 and 5).
- Line 217 has a commented-out `if(temp->CategoryName == category)`.
- `temp` in `monthPrint` and `monthCategoryTotal` could be `const`.
- Optional: a static helper for the node setup repeated 3 times in `monthFindOrCreate`. Not done, because Abdullah asked for no new functions.

### 7.5 UndoStack — done (linked stack, replaces `include/stack.h`)

Detailed plan in `implementations markdown/undoStack.md`.

Header `include/UndoStack.h` (fixed 05-11-2026, every change marked `// CHANGED`):
- Guard `UNDOSTACK_H`. Includes only `ExpenseList.h` (for `EL`) and `Errors.h`.
- `typedef enum UserAction { ACT_ADD, ACT_DELETE, ACT_EDIT } ActionType;` (was `UA`). Plain `DELETE` would clash with `windows.h`.
- `typedef struct StackData { ActionType type; EL* DATA; struct StackData* NEXT; } USTKD;`, the node. `DATA` is the snapshot.
- `typedef struct UndoStack { struct StackData* TOP; int count; struct StackData* result; } USTK;`, the stack. Empty: `USTK undo = {0};`.
- Order in the file: enum, node, stack, prototypes.

| Function | Returns | What it does |
|---|---|---|
| `int undoStackEmpty(USTK* s)` | 1 / 0 | 1 if `s` NULL, `count == 0` or `TOP == NULL` |
| `int undoPush(USTK* s, ActionType type, EL* snapshot)` | SUCCESS / 101 / 100 | mallocs one `USTKD`, stores the pointer (no copy), `NEXT` = old `TOP`, `TOP` = node, `count++`. O(1) |
| `int undoPop(USTK* s)` | SUCCESS / 101 / `STACK_EMPTY` | `result = NULL` first; unhooks `TOP`, `TOP` moves down, popped `NEXT = NULL`, `count--`, node in `s->result`. Frees nothing. O(1) |
| `int undoClear(USTK* s)` | SUCCESS / 101 | walks from `TOP`: save `NEXT`, free `DATA`, free node. Resets `TOP`, `result`, `count`. Does not free a node already popped into `result` (the caller owns it). O(n) |

Still wrong in the header: the comment under `undoPop` says "returns the snapshot".

Snapshot ownership:

| Action | `DATA` pushed | After undo, free |
|---|---|---|
| `ACT_ADD` | malloc'd copy (`NEXT`/`PREV` NULL) | the unlinked real node, the copy, the stack node |
| `ACT_DELETE` | the real node `listUnlink` took out | only the stack node (the list owns the expense again) |
| `ACT_EDIT` | malloc'd copy taken before the edit | the copy and the stack node |

Undo, per action (goes in Tracker's `undoLast`, not in `UndoStack.c`):
- ADD: `listUnlink` the copy's ID, `monthSubtract` its totals.
- DELETE: `insertList` the node back, `monthAdd` its totals.
- EDIT: `findById`, `listUnlink`, `monthSubtract` current values, copy old values back, `insertList` again (date may change), `monthAdd`.

Who wrote what (05/06-11-2026):
- `undoPush`: Abdullah. Only the final `return SUCCESS;` was missing, and he added it.
- `undoPop`: Abdullah, and he fixed all 5 reported problems himself (`&s`, `USTK* temp`, `temp->TOP =`, `s->result->NEXT` NULL read, missing `temp->NEXT = NULL`).
- `undoStackEmpty`: Abdullah. He fixed the missing `return 0`, switched to 1/0, and removed `if(s->result = 0)`.
- `undoClear`: Abdullah's draft. Claude fixed the loop (uninitialised `temp`, `while(s->TOP != NULL)` never ending, node not freed, `NEXT` read after free). Abdullah removed the early return himself.

## 8. Planned modules (not started)

- **ActivityLog**: a permanent CSV log, not a queue (changed 06-11-2026 at Abdullah's request). Full plan: `implementations markdown/activityLog.md`.
  - Done 06-11-2026. `logPush`: Abdullah's draft, Claude finished it (`strftime` args, `f = fopen(LOG_FILE, "a")` + NULL check, `fprintf`, `fclose`, `return SUCCESS`, `<string.h>`). `logPrintLast`: Abdullah wrote the `k < 0` check, Claude wrote the rest. Prints `| TIME - ... | ACTION - ... | TEXT - ... |`.
  - Header: guard, `Errors.h`, `<time.h>` (Abdullah added it back; the line-6 comment saying it was removed is stale), `LOG_FILE "data/activity.csv"`, `LOG_TEXT 96`, `LOG_LINE 128`, `LOG_SHOW_MAX 10`. No structs.
  - Removed: `LE`, `AL`, `LOG_CAP`, `logUpdateCSV`, `logFree`, and the `<time.h>` include (only the `.c` needs it).
  - File line: `DD-MM-YYYY HH:MM,ACTION,text`, no header line. Text is last so commas in it are safe. Actions: ADD, DELETE, EDIT, UNDO, BUDGET, ALERT.
  - `int logPush(const char* action, const char* text)`: `time`, `localtime` (NULL gives `00-00-0000 00:00`), `strftime` `%d-%m-%Y %H:%M`, `fopen` `"a"`, `fprintf` with `%.95s`, `fclose`. Returns SUCCESS / 101 / `FILE_ERROR`.
  - `int logPrintLast(int k)`: k < 0 returns `INVALID_NUMBER`, k == 0 prints nothing, k clamped to 10. Missing or empty file prints `-NO ACTIVITY YET-` and returns SUCCESS. Reads with `fgets` into row `total % k` of a local `char[LOG_SHOW_MAX][LOG_LINE]` ring, then prints min(total, k) rows from `total % k` (or 0 if total < k), wrapping with `% k`.
  - Dashboard: `logPrintLast(5)`. Menu 9: `logPrintLast(10)`.
  - Only ActivityLog touches `data/activity.csv`; Storage handles `expenses.csv` and `budgets.csv`. The timestamp is the one date format outside Date.
  - Abdullah's reason: a permanent CSV is enough, plus a function that prints the last 5-10 lines. Trade-off told to him: the project loses the linked queue; the ring array in `logPrintLast` is still a circular queue.
- **Predictor**: done 13-11-2026. Full notes in `implementations markdown/predictor.md`.
  - Header: `PRED_MIN_MONTHS 3`, `PRED_MIN_DAY 5`, `TREND_BAND 0.05`, `RECUR_MIN_GAP 27`, `RECUR_MAX_GAP 33`, `RECUR_AMOUNT_BAND 0.10`, enum `TrendType`. No struct.
  - Every function returns a status code and takes `Date today`; numbers come back through a pointer.
  - Finished months = months before today's month; today's month is skipped by the forecast, the average and the trends.
  - `projectMonthEnd`, `budgetRunOutDay` (`ceil(budget / rate - 1e-9)`), `forecastNextMonth` (least squares, read at the month after today's), `movingAverage3` (ring of 3), `categoryTrend` (slope / average vs ±5%), `busiestWeekday`, `printRecurring` (skips empty notes and older copies of a bill), `printPredictions` (6 blocks).
  - Static helpers: `monthIndex` (`y*12 + m`), `fitMonths`, `monthSpent`, `sameBill`, `nextMonthSameDay`.
- **Storage**: done 13-11-2026. Full notes in `implementations markdown/storage.md`.
  - Header (Abdullah's, fixed): guard `STORAGE_H`, `EXPENSE_FILE`, `BUDGET_FILE`, `EXPENSE_HEADER` `id,date,category,amount,note`, `BUDGET_HEADER` `category,budget`, `STORE_LINE 256`. Names are capitalised: `LoadExpenses(path, EP*, int *bad)`, `SaveExpenses(path, const EP*)`, `LoadBudgets(path, CP*, int *bad)`, `SaveBudgets(path, const CP*)`.
  - Static helpers: `getRow` (fgets, too-long lines eaten with fgetc), `parseExpenseRow` (strchr at the first 4 commas, note = rest), `parseBudgetRow`, `replaceFile` (remove then rename).
  - Load: missing file = SUCCESS; bad rows counted in `*bad`; file IDs kept; `nextId` at least 1 and above the largest ID. Save: `path.tmp`, `ferror`/`fclose` checked, then `replaceFile`.
  - `budgets.csv` holds every category (budget 0 too) in list order, so menu numbers survive a restart.
  - Storage does not touch totals; Tracker's `rebuildTotals` does them after loading and sets the alert flags silently.
  - Rewritten 13-11-2026 in Abdullah's plain style at his request: `while` walks, no `const char**`, no `(*bad)++`, no scansets.
- **Input**: done 14-11-2026. Full notes in `implementations markdown/input.md` (plan, plus section 10 for what was written).
  - Header: `INPUT_LINE 256`, `INPUT_MAX_AMOUNT 10000000.0`. Includes `Errors.h`, `Date.h`; `Input.c` also includes `CategoryList.h` for `strEqualIgnoreCase`.
  - Status functions (`SUCCESS`, `PARAMETER_NOT_FOUND`, `END_OF_INPUT`; numbers through `*out`): `readLine(prompt, buf, size)`, `readInt(prompt, min, max, *out)` (`INVALID_NUMBER` if `min > max`), `readAmount(prompt, *out)`, `readDate(prompt, today, *out)` (Enter = today, future rejected, `INVALID_DATE` if `today` is bad), `readYesNo(prompt, *out)`, `readText(prompt, buf, size, required)`, `cleanText(buf)` (trim, commas to `;`).
  - Yes/no functions (1/0): `textToInt` (whole text, at most 9 digits) and `textToAmount` (hand walk: digits and one dot only, at most 2 decimals, above 0, at most `INPUT_MAX_AMOUNT`; so `-5`, `1e3`, `inf` are rejected).
  - Static: `eatRestOfLine()`. `readLine` calls `fflush(stdout)` after the prompt and empties `buf` on failure.
  - Only Utility calls Input; Tracker and `main.c` never do. No cancel inside a prompt except Ctrl+Z.
- **Tracker** (the coordinator): done 14-11-2026, see `tracker.md` section 11. Fix made while testing: `changeSpent` no longer checks the budget; each function checks once at the end (an edit used to print the same warning twice). `trackerSave` tries both files. Static `freeAll`. Notes below are the plan, still accurate:
  - Struct `Tracker`: `EP expenses`, `CP categories`, `MP months`, `USTK undo`, `Date today`, `Date lastSeen`. Defines `TRACK_WARN 0.80`, `TRACK_BAR 20`, `TRACK_LOG_SHOW 5`. `Tracker.h` includes every module except Input.
  - 12 functions: `trackerInit(t, *bad)`, `rebuildTotals`, `addExpense`, `deleteExpense`, `editExpense` (all 4 new values passed), `undoLast`, `setBudget` (0 removes), `checkBudget`, `checkMonthRollover`, `drawDashboard`, `trackerSave` (both files), `trackerFree` (saves, then frees).
  - Static: `sameMonth`, `copyExpense` (the undo snapshot), `copyValues`, `changeSpent` (only for today's month, then `checkBudget`), `logAction` (log failures ignored).
  - Main rule: every step that can fail (`malloc` steps: `catFindOrCreate`, `createNode`, the copy, `monthAdd`, `undoPush`) comes before the first step that changes what the user sees. `editExpense` adds the new month totals before taking off the old ones for this reason.
  - The expense stores the category's stored spelling (`food` becomes `Food`). After `addExpense` the new node is in `t->expenses.result`.
  - `FILE_ERROR` from a change means done in memory, not saved.
  - `rebuildTotals`: `monthFree` + `catResetMonth`, one walk (`catFindOrCreate`, `monthAdd`, this month's spending), then alert flags set silently. `checkMonthRollover` refreshes `today` and calls `rebuildTotals` on a new month (log action `MONTH`).
  - `trackerInit` on failure frees the four structures itself and must not save. Order: `LoadBudgets`, `LoadExpenses`, `rebuildTotals`.
  - Only `checkBudget` (alerts) and `drawDashboard` print. Undo: no redo, stack empty after a restart.
- **Utility** (Abdullah's idea): done 14-11-2026, see `utility.md` section 12. Fixes made while testing: `filter cat` passes the stored spelling (ExpenseList's `filterCategory` uses `strcmp`); an edit with nothing changed is skipped. `-` clears a note in `edit`. Extra statics: `readOneId`, `wordToAmount`, `copyCategory`, `noWords`. Notes below are the plan, still accurate:
  - `Utility.h`: includes `Tracker.h`; `UTIL_PROMPT "expense> "`, `UTIL_LINE 256`, `UTIL_MAX_WORDS 3`; `utilityRun(Tracker*)`, `printError(code)`, `printErrorList()`, `printHelp()`, `printManual(cmd)`.
  - New error code planned: `UNKNOWN_COMMAND` 111.
  - Two `static const` tables: errors (code, name, text; 0 and 100 to 112) and commands (name, usage, summary, manual). Manual pages shaped like Linux man pages (NAME, USAGE, DESCRIPTION, EXAMPLES).
  - Static: `splitWords(line, words, max, &rest)` (called once for the command word, then by each command for the words it needs, so the note stays whole), `findCommand`, `printUsage`, `showExpense`, `report` (prints a status; `FILE_ERROR` adds "kept in memory, not saved"), `runCommand` (`if`/`else` chain, returns 1 to leave), and one function per command with words (`cmdAdd`, `cmdDelete`, `cmdEdit`, `cmdList`, `cmdFilter`, `cmdSearch`, `cmdBudget`, `cmdLog`, `cmdError`, `cmdMan`).
  - 19 commands: `add` (one line or prompts), `del`, `edit` (Enter keeps a value), `list [-r]` (Utility walks the list and prints full rows), `filter cat|date|amt`, `search`, `undo`, `budget`, `cats`, `months`, `dash`, `predict`, `log [count]`, `links` (`printForward` + `printBackward`, shows the linked list), `error [code]`, `help`, `man`, `clear`, `exit`.
  - Numbers come from Input's `textToInt` / `textToAmount`; all text goes through `cleanText`. `checkMonthRollover` runs before every command. `END_OF_INPUT` counts as `exit`.
  - Rules: Input still reads the keyboard; Utility never changes a list; no `exit()` inside a command. A bare number is not an error lookup (`error 104` is).
- **main.c**: done 14-11-2026, see `main.md` section 9. As planned, no bug found: `trackerInit(&t, &bad)`, `utilityRun(&t)`, `trackerFree(&t)`. Returns 1 if `trackerInit` fails (after `printError`), prints "Skipped N damaged lines" when `bad` > 0, warns if the last save failed. No keyboard reads, no list logic, no globals, no `exit()`. Old menu to command:

  | Old choice | Command |
  |---|---|
  | 1 Add | `add` |
  | 2 Delete / Edit | `del`, `edit` |
  | 3 View | `list`, `list -r` |
  | 4 Filter / Search | `filter ...`, `search` |
  | 5 Undo | `undo` |
  | 6 Budget | `budget`, `cats` |
  | 7 Dashboard | `dash`, `months` |
  | 8 Predictions | `predict` |
  | 9 Log | `log` |
  | 0 Exit | `exit` |
- **tests/tests.c**: its own `main`, assert checks.
- **data/**: demo data written 15-11-2026 at Abdullah's request (his 3 trial rows backed up to scratchpad `data-backup-15-11\`). No separate `sample.csv`.
  - 156 expenses from 01-06-2026 to 15-11-2026 (5 full months and half of November), 8 categories with budgets, and 200 log lines. CRLF, like the program writes them. Generator: scratchpad `sample\gen_sample.py <folder>` (seed 54, same data every run).
  - Budgets: Food 4500, Groceries 6000, Transport 2000, Rent 0, Bills 4000, Shopping 3000, Entertainment 1500, Health 2500.
  - Recurring every month: rent 15000 (1st), gym fee 1500 (3rd), internet 999 (5th), netflix 649 (12th); electricity (20th) changes by more than 10% so it is not recurring.
  - Food rises month by month, Transport falls. IDs 43, 57, 78 deleted and 80 undone (logged); 2 edits logged. The log was built by replaying all events through Tracker's rules (BUDGET, ADD, DELETE, EDIT, UNDO, ALERT at 80%/100% once, MONTH).
  - Checked on a copy: loads with 0 damaged lines; Food 84% (`add 800 Food dinner` gives the ALERT), Shopping 112% OVER, forecast 34166.70, Food runs out on day 18, 4 recurring bills, busiest day Saturday.
  - Running the program saves after every change, so the demo data changes as it is used. Keep a copy of `data/` (or rerun the generator) to reset it.
- **README.md**: done 14-11-2026 (written by Claude, about 430 lines). Sections: what it does, build and run, commands, how the files fit (layer diagram), the five data structures (a diagram and the reason for each), the path of one `add` through every module, predictions with worked examples and a least-squares picture, data files and the `.tmp` save, complexity table, error codes, folder layout, limits. Diagrams are plain text in code blocks so they show the same everywhere. Keep it in step if commands or structures change.

Final planned tree adds `include/` UndoStack.h, ActivityLog.h, Predictor.h, Storage.h, Input.h, Tracker.h, Utility.h; the matching `src/*.c` plus `main.c`; `tests/tests.c`; `data/`; `build/` (not submitted); `README.md`.

## 9. Build order from here

1. ~~Finish MonthList.~~ Done 04-11-2026.
2. ExpenseList cleanups: `filterCategory` case-insensitive, `searchNote` lower-cased copies.
3. ~~Date: `dateToText`, `weekday`, `daysBetween`.~~ Done 13-11-2026.
4. ~~Input~~, ~~Tracker~~, ~~Utility~~ and ~~main.c~~ done 14-11-2026: the program runs. Original step: then Utility with `help`, `error`, `add`, `list`, `exit` and the three-call `main.c`. This gives the first runnable program. (Changed 14-11-2026: was `main.c` with a numbered menu.)
5. ~~Storage~~ done 13-11-2026 (written early). Left: `rebuildTotals` and the Tracker calls.
6. ~~UndoStack~~ done 06-11-2026 (delete `stack.h`). ~~ActivityLog~~ done 06-11-2026 (create `data/`). Then then delete, edit, undo, alerts and the dashboard.
7. Wire MonthList into add, delete, edit and undo.
8. ~~Predictor.~~ Done 13-11-2026 (written early). Left: call it from menu 8 and `drawDashboard`.
9. `tests.c`, ~~`sample.csv`~~ (demo data in `data/`, 15-11-2026), ~~README~~ (done 14-11-2026).

Housekeeping:
- ~~Delete `src/Date.o` and `src/ExpenseList.o`~~ done 14-11-2026. Build only into `build/`, straight from the `.c` files (no `.o` files kept).
- ~~Delete `include/stack.h`~~, ~~fix the `undoPop` comment~~, ~~remove the duplicate `#include"CategoryList.h"` in `MonthList.c`~~: all done 11-12-2026.
- Update the artifact guide whenever a function is finished.

## 10. Testing

- Tests live in the scratchpad, never in the project.
- Scratchpad of the 03/04-11-2026 sessions: `C:\Users\abdul\AppData\Local\Temp\claude\c--Users-abdul-programingcodes-DSA-proj-ExpenseTracker\30c80235-e608-4b39-b5b5-54efecc4fe0e\scratchpad\`. Windows may clear it.
- Scratchpad of the 05/06-11-2026 sessions: `C:\Users\abdul\AppData\Local\Temp\claude\f12493d95ea0c355\30c80235-e608-4b39-b5b5-54efecc4fe0e\scratchpad\`. Passing there: `t_ush` (header), `t_push`, `t_pop`, `t_clear`; ActivityLog tests in `logt\` (`t_lpush`, `t_lpush2`, `t_lprint`), run from `logt\` so they use its own `data\`. Build each with `src/UndoStack.c`.
- UndoStack tests cover: NULL to every function; pop on empty gives `STACK_EMPTY` with `result` NULL; push 2 then pop returns newest first with `NEXT` NULL and `count` going down; clear on empty, with 3 nodes, twice, and push again after clear; a popped node is left alone by clear.
- 13-11-2026 tests in the same scratchpad: `t_date2.c` (daysBetween, weekday, dateToText) and `predt\t_pred.c` (every Predictor function and both screens). Build the Predictor test with `src/Predictor.c src/Date.c src/ExpenseList.c src/CategoryList.c src/MonthList.c -lm`.
- Storage tests (13-11-2026): `stt\t_helpers.c` (the 4 helpers, written before the plain-style rewrite, so its calls are stale) and `stt2\t_store.c` (round trip, bad rows, budgets, errors; passing). Build with `src/Storage.c src/ExpenseList.c src/CategoryList.c src/Date.c`.
- Input tests (14-11-2026) in scratchpad folder `inpt\`: `t_input.c` (80 checks), `gen.py` (writes `in.txt`, `in_crlf.txt`, `empty.txt`), `t_link.c` (every `src/*.c` linked). Run `t.exe < in.txt`. Build with `src/Input.c src/Date.c src/CategoryList.c`. Passed with LF, CRLF and piped input; the empty file ends by itself.
- Tracker tests (14-11-2026) in scratchpad `trk\`: `t_tracker.c` (all section-9 cases; build with every `src/*.c` except Input, Utility; `-lm -Wl,--wrap=malloc,--wrap=free` to count allocations; run from `trk` so its own `data/` is used) and `t_dbg.c` (records addresses; only MinGW start-up frees show up). All passed, nothing leaked.
- Utility tests (14-11-2026) in scratchpad `utl\`: `drv.c` (three-call main), `gen.py` writes `commands.txt` (about 120 lines) and `eof.txt`, `wrap.c` prints leaked blocks. Build from the project folder: `gcc -std=c11 -Iinclude <utl>/drv.c src/*.c -o <utl>/drv.exe -lm`, then run inside `utl` with `drv.exe < commands.txt`. All outputs as expected, 0 leaked blocks.
- main.c tests (14-11-2026) in scratchpad `mainT\`: a copy of `tracker.exe` run with its own `data/` (section 7 of `main.md`), plus `wrapfail.c` (env `FAIL_AT=n` makes malloc call n fail; counts leaked blocks). All passed; a failed start returns 1, leaks nothing and leaves `expenses.csv` unchanged.
- Smoke test of the rebuilt program (14-11-2026 21:57) in scratchpad `smoke\`: help, add, budget warning, list, dash, undo, error 108, exit. All worked.
- Build a MonthList test with `MonthList.c CategoryList.c Date.c`.
- Passing tests there: `t_core`, `t_back`, `t_cat`, `t_range`, `t_amount`, `t_note`, `t_free`, `t_mfind`, `t_mfoc`, `t_madd`, `t_msub2`, `t_mct`, `t_mprint`, `t_mfree`, `parse_test`.
- `t_mprint` takes an argument: `null`, `empty`, `full` or `gap`.
- `codes_test`, `insert_test` and `unlink_test` are stale: they use the old pointer-returning API.
- MonthList tests cover:
  - gap filling after TAIL and before HEAD;
  - year wrap both ways;
  - month total equals the sum of its categories after every add;
  - clamping at 0;
  - case-insensitive category match;
  - NULL parameters;
  - printing gap months without a crash;
  - free resetting the list, double free safety, and reuse after free.

## 11. History

- **Before 03-11-2026:** Date, ExpenseList and CategoryList written and fixed. Error codes moved to `Errors.h`. The artifact guide was created.
- **03-11-2026:**
  - `printBackward` finished.
  - MonthList header fixed (include guard, `Date.h`, `MC`, `result` replacing `int tail`, `char MonthName` removed).
  - `MONTH_NOT_FOUND` and `INVALID_DATE` added.
  - `monthKey`, `monthFind`, `monthFindOrCreate`, `monthAdd` and `monthSubtract` fixed after review.
  - `monthCategoryTotal` fixed by Abdullah over several checks.
  - This file was created.
- **04-11-2026:** `monthPrint` and `monthFree` were finished.
  - `monthPrint`: the user's draft had a missing brace and a NULL read on gap months. It printed only the first category and returned inside the loop.
  - `monthFree`: Claude finished the user's draft. It read `temp->cats` before the loop and had an empty `if()`.

- **05-11-2026:**
  - `UndoStack.h` fixed after review (guard, includes, enum moved first and renamed `ActionType`, `type`/`NEXT` added to his `StackData`, `TOP` type, `result`, empty-stack comment).
  - `Errors.h`: `STACK_EMPTY` 107, `STACK_FULL`/`MEMORY_LEAK`/duplicates removed.
  - Prototypes checked: `undoPop` changed by him from `EL*` to `int`, `undoStackFull` removed, `undoClear` added. Claude rewrote the `undoPush` comment.
  - `implementations markdown/undoStack.md` written.
  - Explained why the stack stays a parameter, not a global.
- **06-11-2026:** `undoPush`, `undoPop`, `undoStackEmpty` and `undoClear` finished and tested. Artifact version 9 published.
  - ActivityLog planned as a linked queue (`activityLog.md`, artifact v10). Abdullah wrote the structs; Claude fixed them (guard, `EL* data` to `text`, node `FRONT`/`REAR` to `NEXT`, `AL` pointers to `struct LogEntry*`, `ActivtyLog` typo, constants), then removed the CHANGED comments on request.
  - Abdullah then chose a permanent CSV log instead of the queue. Header rewritten, `FILE_ERROR` 108 added, `activityLog.md` rewritten, artifact v11.
  - Asked about libcsv: advised plain stdio (format has no quoted fields; libcsv needs `-lcsv` and an install). A `__has_include` switch was advised against: header present does not mean library linked.
  - `logPush` and `logPrintLast` finished and tested. Abdullah added `INVALID_NUMBER` 109. Artifact v12.
- **07-11-2026:** Predictor plan with 4 diagrams added to the artifact (v13). `Predictor.h` written by Claude (constants, `TrendType`, 8 prototypes); every function now takes `Date today`.
- **13-11-2026:**
  - Abdullah proposed loading only the last 30-50 expenses and storing totals and predictions in the CSV. Advised against: about 9,000 rows over 5 years is about 1.3 MB and loads in milliseconds; a partial list breaks the filters, search, undo, Predictor and saving; stored totals go stale. Keep: load everything, `rebuildTotals`, save after every change.
  - Explained that today nothing survives a restart (no Storage, Tracker or main.c yet); `loadExpenses` will load every row.
  - Date extras and `NOT_ENOUGH_DATA` 110 added. `Predictor.c` written in full by Claude from the plan; all tests passed. `predictor.md` written. Artifact v14.
  - Storage plan given in chat. Abdullah wrote `Storage.h`; check found no guard, `const EP*` on load, no `int *bad`, `data` for `date` in the header, `lsit` (he fixed that himself). Fixed.
  - His `LoadExpenses` start had `bad = 0` (pointer, not count) and `if(!fopen(...))` (FILE* thrown away). Claude finished it and wrote the helpers and the other 3 functions; all tests passed. Rewritten in his plain style on request. `storage.md` written, `csv making.md` marked replaced. Artifact v15 (8 Storage mistakes logged).
- **14-11-2026:** Abdullah proposed `utility.h`/`utility.c`: a Linux-style command prompt (`help`, `man`, error codes) instead of a GUI or numbered menu. Agreed, with changes: `error [code]` instead of a bare number, an error-text table, `help` plus `man <cmd>`, Input still reads the keyboard, `main.c` reduced to three calls, `UNKNOWN_COMMAND` 111. `utility.md` written; artifact v16 (Utility section with before/after diagrams, main.c section, map, build order, file structure).
  - Input plan written to match the artifact and the Utility plan: `input.md` (9 functions, `END_OF_INPUT` 112, tests from a redirected file). Not yet in the artifact.
  - Detailed plans written for the last three files: `tracker.md` (12 functions, the fail-first rule, ownership table), `utility.md` (rewritten in detail: two tables, `splitWords` called per command, 19 commands, `links` added, `list` prints full rows) and `main.md` (three calls). None of these is in the artifact yet: its Tracker, Utility and Input sections still show the earlier outlines.
  - Model switched to Fable 5.2. `Input.h` and `Input.c` written by Claude from `input.md` (Abdullah: "start implementing"). `END_OF_INPUT` 112 added to `Errors.h` with the tag `// CHANGED FABLE`, which he asked for on any change to another file; nothing else was touched. First test run passed (80 checks; LF, CRLF, pipe, empty file; all nine sources link). Artifact v17, `input.md` section 10.
  - Model switched to Opus 5.5. `Tracker.h`/`.c` and `Utility.h`/`.c` written by Claude from `tracker.md` and `utility.md` (Abdullah: "start implementing", one after the other). Only other change: `UNKNOWN_COMMAND` 111 in `Errors.h`, tagged `// CHANGED FABLE` as he asked. Bugs found by testing and fixed: repeated budget warning during an edit (Tracker); `filter cat food` matching nothing and unchanged edits being recorded (Utility). All tests passed, 0 leaked blocks. Artifact v18. Open: `main.c`.
  - `main.c` written by Claude from `main.md` (41 lines; no other file changed, so no CHANGED FABLE/opus tag needed). `build/` created and the full build works. Tested on a scratchpad copy, never on the real `data/`: all `main.md` cases, exit codes 0 and 1, forced malloc failures at start-up (no leak, data untouched). Artifact v19. The whole program now runs; left: `tests/tests.c`, `sample.csv`, README, and the housekeeping list.
  - Rebuilt on request: all 12 files compile with 0 warnings, `build/tracker.exe` made again from clean (no source had changed). Smoke test on a scratchpad copy passed. Artifact v20 (build note; test build command now lists Input, Tracker, Utility).
  - Deleted `src/Date.o` (28-10) and `src/ExpenseList.o` (29-10) at Abdullah's request. Advice given: delete them (stale, unused, build output does not belong in `src/`) and do not keep one `.o` per module (12 files build in a second or two; kept `.o` files go stale and need a Makefile). No `.o` files left in the project. Artifact v21.
  - `README.md` written by Claude with plain-text diagrams (layers, each structure, one command's path, the forecast line, the safe save). Every claim was checked against the code; the layer diagram was redrawn once because it showed an arrow from Tracker to Input. Artifact v22. Left: `tests/tests.c`, `sample.csv`, and the housekeeping list.
- **15-11-2026:** Demo data written into `data/` (156 expenses June to mid-November, 8 budgets, 200 log lines) at Abdullah's request; his trial rows backed up first. Verified in the real program on a copy. Artifact v23. Left: `tests/tests.c` and the housekeeping list.
- **16/17-11-2026:** `ExpenseTracker_Project_Report.docx` written in the project root (103 pages, A4).
  - Contents: title page (problem statement and a details table), contents list, introduction, abstract with the whole-project diagram, project structure, data structures (C built-ins and every defined structure, each with a diagram and code), all 119 functions (explanation, returns, time, full code), control flow, testing with a real session, issues faced, future plans, what I learned, and two appendices (commands, error codes).
  - 10 diagrams, drawn with matplotlib.
  - Code snippets are pulled from the source files automatically. `// CHANGED: was ...` history comments and 'ARTIFACT DEFINITION' labels are stripped; no code line was changed (checked by script).
  - Placeholders highlighted yellow on the title page for Abdullah to fill in: surname, SRN, roll number, semester/section, course code, faculty, department, institution.
  - The problem statement wording was rebuilt from the three requirements in the artifact; Abdullah should check it against the official text.
  - Generator in scratchpad `report\`: `extract.py` (functions to code.json), `diagrams.py`, `content.py` (all text), `build.js` (docx, needs `npm install docx` in that folder), `finalize.ps1` (Word updates the contents list and exports a PDF). Rerun `python extract.py`, `python content.py`, `node build.js`, then `finalize.ps1` after code changes.
- **17-11-2026:** At Abdullah's request, 141 of the 176 `// CHANGED` comments were removed from `include/` and `src/`; the 35 kept (20%) are the ones that explain why a line is written that way (NULL checks, save NEXT before free, `const` because it only reads, sorted-list early stop, the two `CHANGED FABLE` codes in `Errors.h`). History-only comments ("was ...", "removed ...") went first.
  - Only the 15 files that had such comments changed; `Input`, `Tracker`, `Utility`, `CategoryList.c`, `Predictor.c` and `main.c` are untouched. Line endings kept.
  - Checked: the code with all comments removed is identical before and after; 0 warnings; the old and new builds give the same output on the full demo script (309 lines) and save identical CSV files.
  - Backup of the code before the change: scratchpad `code-backup-17-11\`. Script: scratchpad `strip_changed.py` (`plan` / `apply`), check: `verify_strip.py`.
  - `build/tracker.exe` could not be rebuilt at that moment because the program was running; it behaves the same (only comments changed). Rebuild after closing it.
- **11-12-2026:** Ready for GitHub. Deleted `include/stack.h` and a stray `nul.exe`; `UndoStack.h` `undoPop` comment now says what it returns; duplicate `CategoryList.h` include removed from `MonthList.c`. Added `.gitignore` (build/, *.exe, *.o, editor files, data/*.tmp). Rebuilt: 0 warnings. Git repo (branch main) has every project file staged, no commit or remote yet. The report still has its yellow placeholders.

## 12. Mistakes Abdullah repeats (watch for these when checking)

- `if(func())` on a status code: inverted, because SUCCESS is 0.
- `if` with two statements and no braces: only the first is guarded (`monthPrint`).
- Assigning to `out` instead of `*out` (also `bad = 0` in `LoadExpenses`).
- Using one pointer for both the month walk and the category walk (the `ML*` / `MC*` mix-up).
- Reading through a pointer just checked to be NULL (`monthPrint` gap month).
- Reading `temp->field` before checking `temp` for NULL (`monthFree` draft).
- Missing `temp = temp->NEXT`, which loops forever.
- Returning inside the loop (gives up after the first node).
- Missing final `return`, or returning SUCCESS when nothing matched.
- Printing only the first inner node instead of looping the inner list.
- `=+` instead of `+=`.
- Comparing strings with `==` instead of `strEqualIgnoreCase` or `strcmp`.
- Using the typedef name inside its own struct (`ML* NEXT` instead of `struct MonthList* NEXT`).
- Walking from `result` instead of `HEAD`.
- Using an uninitialised pointer: `USTK* temp; temp->TOP = ...` (`undoPop`), `USTKD* temp; temp->NEXT = ...` (`undoClear`).
- Forgetting the December/January wrap.
- Linking the new node to the wrong pointer (`temp->NEXT = newnode` cut off the month chain).
- Moving to `NEXT` without freeing, or freeing before saving `NEXT`.
- Loop condition on something the loop never changes (`while(s->TOP != NULL)` in `undoClear`).
- `=` instead of `==` in an `if` (`if(s->result = 0)`).
- Passing `&s` when `s` is already a pointer.
- Node type and container type mixed up (`USTK*` for a node, `TOP` typed as `struct UndoStack*`).
- Throwing away a return value that is needed (`fopen("f", "a")` in `logPush`, `if(!fopen(path, "r"))` in `LoadExpenses`).
- `const` on a parameter the function changes (`const EP*` on `LoadExpenses`).
