# Expense Tracker

A console expense tracker written in plain C11 for DSA project 54. Every data structure in it is built by hand from `struct`s and pointers: there is no library list, stack or queue.

You type commands at a prompt, like in a Linux terminal:

```
expense> add 250 Food lunch with team
Added | ID - 1 | DATE - 14-11-2026 | CATEGORY - Food | AMOUNT - 250.00 | NOTE - lunch with team |
expense> budget Food 300
WARNING: Food has used 83% of its budget (250.00 of 300.00)
Budget for Food set to 300.00
expense> del 99
Error 102 ID_NOT_FOUND: no expense has this ID, type list to see the IDs
expense> undo
Undone
expense> exit
Saved. Bye
```

## Contents

1. [What it does](#1-what-it-does)
2. [Build and run](#2-build-and-run)
3. [Commands](#3-commands)
4. [How the files fit together](#4-how-the-files-fit-together)
5. [The data structures](#5-the-data-structures)
6. [What happens on one command](#6-what-happens-on-one-command)
7. [Predictions](#7-predictions)
8. [Data files](#8-data-files)
9. [Complexity](#9-complexity)
10. [Error codes](#10-error-codes)
11. [Folder layout](#11-folder-layout)
12. [Limits](#12-limits)

## 1. What it does

- **Records expenses** with an amount, a category, a note and a date, and keeps them sorted by date.
- **Changes them safely:** delete, edit, and undo for the last add, delete or edit.
- **Shows them:** the whole list forwards or backwards, or filtered by category, date range, amount range or a word in the note.
- **Tracks budgets:** one monthly budget per category, with a warning at 80% and an alert at 100%, each shown once.
- **Totals by month:** every month's total and its split by category.
- **Predicts:** the month-end total, the day a budget will run out, next month's total, rising and falling categories, the busiest weekday and recurring bills.
- **Remembers:** everything is saved to CSV files after every change and loaded again at the next start. Every action is also written to a permanent activity log.
- **Explains itself:** `help` lists the commands, `man <command>` explains one, and every failure is printed as a name and a sentence, not just a number.

## 2. Build and run

You need `gcc` (tested with MinGW gcc 6.3.0 on Windows). From the project folder:

```
mkdir build
gcc -std=c11 -Wall -Wextra -g -Iinclude src/*.c -o build/tracker.exe -lm
build\tracker.exe
```

- **Run it from the project folder.** The data paths are relative (`data/expenses.csv`), so starting it from inside `build/` makes every save fail with `FILE_ERROR`.
- **The `data/` folder must exist.** The CSV files inside it are created on the first save.
- **`-lm` is needed** because the predictions use `math.h`.
- **To leave**, type `exit`, or press Ctrl+Z then Enter. Both save first.

## 3. Commands

Commands ignore upper and lower case. Wrong words after a command print its usage line and change nothing.

| Command | What it does |
|---|---|
| `add <amount> <category> [note]` | Adds an expense dated today. The category is one word; the rest of the line is the note |
| `add` | Asks for the amount, category, note and date one at a time. Use it for a category of several words or another date |
| `del <id>` | Shows the expense, asks y/n, then deletes it |
| `edit <id>` | Asks for each value with the old one in `[ ]`. Enter keeps it; `-` clears the note |
| `list`, `list -r` | Every expense, oldest first, or newest first with `-r` |
| `filter cat <name>` | Every expense of one category |
| `filter date <from> <to>` | Every expense between two dates, both included (DD-MM-YYYY) |
| `filter amt <min> <max>` | Every expense between two amounts |
| `search <text>` | Every expense whose note contains the text |
| `undo` | Takes back the last add, delete or edit |
| `budget <category> <amount>` | Sets a monthly budget; 0 removes it |
| `cats` | The categories with this month's spending and budgets |
| `months` | Every month's total and its categories |
| `dash` | The dashboard: this month, projection, forecast, a bar per category, the last actions |
| `predict` | The prediction screen |
| `log [count]` | The last actions from the activity log, 10 at most |
| `links` | The expense list printed from `HEAD` and from `TAIL`, to show the doubly linked list |
| `error [code]` | Explains one error code, or lists them all |
| `help`, `man <command>` | The command list, or one command in detail |
| `clear`, `exit` | Clears the screen; saves and leaves |

## 4. How the files fit together

Every module is a header in `include/` and a source file in `src/`. A file only uses the rows below it, so the program was built and tested from the bottom up.

```
 PROMPT                      +-----------+
                             |  main.c   |   trackerInit, utilityRun, trackerFree
                             +-----+-----+
                                   | utilityRun
                                   v
                             +-----------+
                             |  Utility  |   reads commands, prints help, man and errors
                             +--+-----+--+
                     reads a    |     |    one call
                     line       |     |    per command
                                v     v
 CONTROL             +-----------+   +-----------+
                     |   Input   |   |  Tracker  |   keeps every total right
                     | keyboard  |   |           |
                     +-----------+   +--+-----+--+
                                        |     |
                                        v     v
 SERVICES                  +-----------+     +-----------+
                           | Predictor |     |  Storage  |
                           | read-only |     | CSV load  |
                           |   maths   |     | and save  |
                           +-----------+     +-----------+
                                    |           |
                                    v           v
 STRUCTURES  +-------------+ +--------------+ +-----------+ +-----------+ +-------------+
             | ExpenseList | | CategoryList | | MonthList | | UndoStack | | ActivityLog |
             |   doubly    | |    singly    | |  list of  | |  linked   | |  CSV file + |
             |   linked    | |    linked    | |   lists   | |   stack   | | ring buffer |
             +-------------+ +--------------+ +-----------+ +-----------+ +-------------+

 BASE                              +----------------+
                                   |  Date, Errors  |
                                   +----------------+
```

`main.c` also calls `trackerInit` and `trackerFree` directly. Tracker uses every structure, and Predictor and Storage only read or fill them.

Four rules keep the program correct:

| Rule | Why |
|---|---|
| Only **Tracker** changes more than one structure | The list, the totals, the undo stack and the files can never disagree |
| Only **Input** reads the keyboard | Whole lines with `fgets`, never `scanf`, so no prompt is ever skipped |
| Only **Utility** reads commands and prints error text | One place for every message |
| Every function returns `SUCCESS` (0) or an error code | Results come back through pointers; nothing returns `NULL` to mean failure |

## 5. The data structures

### 5.1 ExpenseList: a doubly linked list, sorted by date

Each node holds an ID, amount, category, note and date, with a pointer to the next node and one to the previous.

```
            HEAD                                                TAIL
             |                                                   |
             v                                                   v
 NULL <-- +--------+ <------> +--------+ <------> +--------+ --> NULL
          | ID 3   |   NEXT   | ID 1   |   NEXT   | ID 2   |
          | 10-10  |   PREV   | 01-11  |   PREV   | 14-11  |
          | 400.00 |          | 300.00 |          | 250.00 |
          +--------+          +--------+          +--------+
            oldest                                  newest
```

- **Why doubly linked:** `list -r` walks backwards from `TAIL`, and a node can be taken out without finding the one before it.
- **Why sorted:** the filters and the predictions read the dates in order. A new expense is almost always the newest, so it is added at `TAIL` in one step.
- **IDs never change.** An edit that moves the date unlinks the node and inserts it again; the ID stays.

### 5.2 CategoryList: a singly linked list

One node per category: its name, monthly budget, this month's spending and two alert flags.

```
 HEAD --> +----------------+ --> +----------------+ --> +----------------+ --> NULL
          | 1 Food         |     | 2 Rent         |     | 3 Travel       |
          | budget 5000    |     | budget 0       |     | budget 1500    |
          | spent  4100    |     | spent  1200    |     | spent   300    |
          | alert80 = 1    |     |                |     |                |
          +----------------+     +----------------+     +----------------+
```

- **Why singly linked:** categories are only added at the end and never removed, so one pointer is enough.
- **Why a list at all:** there is no fixed number of categories; the user makes them by typing a new name.
- Names match without regard to case, so `food` and `Food` are one category.

### 5.3 MonthList: a list of lists

One node per month, in order. Each month has its own small list of category totals.

```
 HEAD                                                        TAIL
  |                                                           |
  v                                                           v
+---------+        +---------+        +---------+        +---------+
| 08-2026 | -----> | 09-2026 | -----> | 10-2026 | -----> | 11-2026 | --> NULL
|  9500   |        |    0    |        |  11000  |        |   979   |
+----+----+        +---------+        +----+----+        +----+----+
     | cats          (a gap month,         | cats             | cats
     v                no expenses)         v                  v
 +--------+                            +--------+         +--------+
 | Food   |                            | Rent   |         | Food   |
 | 3500   |                            | 8000   |         |  729   |
 +---+----+                            +---+----+         +---+----+
     v                                     v                  v
 +--------+                            +--------+         +------------+
 | Rent   |                            | Food   |         | Eating out |
 | 6000   |                            | 3000   |         |    250     |
 +---+----+                            +---+----+         +-----+------+
     v                                     v                    v
    NULL                                  NULL                 NULL
```

- **Why:** the month screen and the predictions need each month's total at once, without adding up every expense again.
- **Gap months are filled in** with a total of 0, so the months are always next to each other. The forecast needs that.
- Each month's total always equals the sum of its category nodes.

### 5.4 UndoStack: a linked stack

Every add, delete and edit pushes one node. `undo` pops the newest and reverses it.

```
   TOP
    |
    v
+------------+      the newest action, undone first
| ACT_EDIT   | --> snapshot: a copy of expense #1 before the edit
+-----+------+
      v
+------------+
| ACT_DELETE | --> snapshot: the real node of expense #4, taken out of the list
+-----+------+
      v
+------------+
| ACT_ADD    | --> snapshot: a copy of expense #5
+-----+------+
      v
     NULL
```

- **Why a stack:** undo must reverse the newest action first. Last in, first out.
- **Why linked:** there is no limit on how many actions can be undone.
- **Who owns a deleted expense:** the stack. Undo hands it back to the list; otherwise it is freed when the program closes. No node is ever freed twice.

### 5.5 ActivityLog: a file with a ring buffer

Every action is appended as one line to `data/activity.csv` and is never cleared. To show the last `k` lines, the file is read once through a small array that is filled in a circle: each new line overwrites the oldest.

```
 lines read so far:  L1  L2  L3  L4  L5  L6  L7          k = 3

 after L1..L3        after L4            after L7
 +----+----+----+    +----+----+----+    +----+----+----+
 | L1 | L2 | L3 |    | L4 | L2 | L3 |    | L7 | L5 | L6 |
 +----+----+----+    +----+----+----+    +----+----+----+
                       ^ overwrote L1          ^ oldest kept line is here
                                          printed in order: L5, L6, L7
```

- **Why a ring:** the newest `k` lines of a file of any length are kept using only `k` rows of memory.
- The same idea gives the moving average of the last 3 months in the predictions.

## 6. What happens on one command

`add 250 Food lunch` goes through every layer. Tracker does all the steps that can fail first, so a failure halfway leaves nothing half-done.

```
 expense> add 250 Food lunch
        |
        v
 +-------------+   reads the line          +---------+
 |   Utility   |-------------------------->|  Input  |
 |             |<--------------------------|         |
 +------+------+   splits the words,       +---------+
        |          checks the amount
        v
 +-------------+   steps that can fail (they allocate memory):
 |   Tracker   |     1. find or create the category        CategoryList
 |  addExpense |     2. create the expense node            ExpenseList
 |             |     3. copy it for undo
 |             |     4. add to the month totals            MonthList
 |             |     5. push the copy                      UndoStack
 |             |
 |             |   steps that cannot fail:
 |             |     6. link the node into the list        ExpenseList
 |             |     7. add to this month's spending,
 |             |        check the budget (80%, 100%)       CategoryList
 |             |     8. write a log line                   ActivityLog
 |             |     9. save both CSV files                Storage
 +------+------+
        |
        v
 Added | ID - 1 | DATE - 14-11-2026 | CATEGORY - Food | AMOUNT - 250.00 | NOTE - lunch |
```

`undo` then pops the copy, takes the real node out of the list, subtracts it from the month and the category, and saves again.

## 7. Predictions

The predictor only reads the lists. It keeps no data of its own and changes nothing. A "finished month" is any month before the current one.

| Prediction | How it is worked out | Example |
|---|---|---|
| Month-end projection | spent so far / day of the month x days in the month. Shown from day 5 | 5400 by day 12 of 31 gives 13950 |
| Budget run-out day | budget / (spent per day), rounded up | 12000 at 450 a day gives day 27 |
| Next month's total | A least-squares line through the finished months' totals. With fewer than 3 months, their average | 8000, 9000, 9500, 11000 gives 12700 |
| 3-month moving average | The mean of the last 3 finished months | 9000, 9500, 11000 gives 9833.33 |
| Category trend | The slope of that category's line divided by its average: above +5% rising, below -5% falling | Food rising |
| Busiest weekday | Total spending on each weekday | Friday, 66.7% |
| Recurring bills | Two payments with the same category and note, 27 to 33 days apart, amounts within 10% | Rent, next due 04-12-2026 |

The least-squares line, pictured:

```
 total
 12700 |                              o   <- forecast, read off the line
       |                         .
 11000 |                    x
       |               .
  9500 |          x
  9000 |     x
  8000 | x
       +-----------------------------------
         Jul  Aug  Sep  Oct  (Nov) Dec
                             current month, half over, skipped
```

## 8. Data files

All three live in `data/`. They are plain text and open in any editor.

| File | Line format | Written by |
|---|---|---|
| `expenses.csv` | `id,date,category,amount,note` | Storage, after every change |
| `budgets.csv` | `category,budget` (every category, in order) | Storage, after every change |
| `activity.csv` | `DD-MM-YYYY HH:MM,ACTION,text` | ActivityLog, one line appended per action |

```
id,date,category,amount,note
1,01-11-2026,Food,300.00,
2,14-11-2026,Food,250.00,lunch with team
3,14-11-2026,Food,99.00,a; b
```

Saving never damages the old file. The new data goes to a temporary file first, and only a complete file replaces the old one:

```
 list in memory --write--> expenses.csv.tmp --(written and closed without error?)
                                                   |                   |
                                                  yes                  no
                                                   v                   v
                                       remove expenses.csv      delete the .tmp,
                                       rename .tmp to it        old file untouched
```

- A comma typed in a category or note is turned into `;`, so it can never break a row.
- A damaged line is skipped and counted when loading: `Skipped 1 damaged lines in the data files`.
- A missing file on the first run is not an error.

## 9. Complexity

`n` = expenses, `c` = categories, `m` = months, `k` = lines asked for.

| Operation | Time | Why |
|---|---|---|
| Add an expense dated today | O(c + m) | Added at `TAIL` in O(1); the category and month are found by walking their lists |
| Add an expense with an older date | O(n) | Walks to its sorted place |
| Find, delete or edit by ID | O(n) | Walks from `HEAD`; unlinking the node is O(1) |
| List, filter, search | O(n) | One walk |
| Find a category | O(c) | One walk |
| Find a month | O(m) | One walk |
| Undo push, undo pop | O(1) | Only `TOP` changes |
| Write a log line | O(1) | Appended to the file |
| Show the last `k` log lines | O(lines in the file) time, O(k) memory | The ring buffer |
| Projection, run-out day | O(1) | A formula |
| Forecast, moving average, trend | O(m) | One walk over the months |
| Busiest weekday | O(n) | One walk |
| Load at start | O(n) | The file is sorted, so every row is added at `TAIL` |
| Rebuild the totals at start | O(n x (c + m)) | Each expense finds its category and month |
| Save | O(n + c) | One walk of each list |

## 10. Error codes

Every function returns one of these. Type `error` in the program for the same list, or `error 108` for one.

| Code | Name | Meaning |
|---|---|---|
| 0 | `SUCCESS` | It worked |
| 100 | `MEM_ALLOCATION_FAIL` | Out of memory, the action was not done |
| 101 | `PARAMETER_NOT_FOUND` | A required value was missing |
| 102 | `ID_NOT_FOUND` | No expense has this ID |
| 103 | `CATEGORY_NOT_FOUND` | No category has this name |
| 104 | `INVALID_AMOUNT` | The amount must be above 0 |
| 105 | `MONTH_NOT_FOUND` | There are no expenses in that month |
| 106 | `INVALID_DATE` | Not a real date |
| 107 | `STACK_EMPTY` | Nothing to undo |
| 108 | `FILE_ERROR` | A file could not be opened or saved |
| 109 | `INVALID_NUMBER` | The number is out of range |
| 110 | `NOT_ENOUGH_DATA` | Not enough data yet for this prediction |
| 111 | `UNKNOWN_COMMAND` | Not a command |
| 112 | `END_OF_INPUT` | The input ended (Ctrl+Z) |

## 11. Folder layout

```
ExpenseTracker/
├── README.md
├── include/                  headers: structs and prototypes
│   ├── Errors.h              the status codes shared by every module
│   ├── Date.h                dates, leap years, weekday, days between
│   ├── ExpenseList.h         doubly linked list of expenses
│   ├── CategoryList.h        singly linked list of categories
│   ├── MonthList.h           list of months, each with a list of categories
│   ├── UndoStack.h           linked stack of actions
│   ├── ActivityLog.h         the permanent log file
│   ├── Predictor.h           the predictions
│   ├── Storage.h             CSV load and save
│   ├── Input.h               every keyboard read
│   ├── Tracker.h             the coordinator
│   └── Utility.h             the command prompt
├── src/                      one .c file per header, plus main.c
├── data/                     expenses.csv, budgets.csv, activity.csv
├── build/                    tracker.exe (made by the build command)
├── implementations markdown/ the plan and notes for each module
└── PROJECT_STATUS.md         the state of the project and its history
```

`main.c` is three calls: load everything (`trackerInit`), run the prompt (`utilityRun`), save and free everything (`trackerFree`).

## 12. Limits

- A category typed on the `add` line is one word. Use `add` alone for longer names.
- Undo covers the changes of the current run only. It starts empty after a restart, and there is no redo.
- Setting a budget cannot be undone.
- Amounts have at most 2 decimals and go up to 1,00,00,000.
- Dates in the future are not accepted.
- `clear` uses the Windows `cls` command.
- Do not open `expenses.csv` in Excel while the program runs: Excel locks the file and the save fails.
