# ActivityLog implementation

Files: `include/ActivityLog.h` and `src/ActivityLog.c`, both done and tested on 06-11-2026.
Depends on: `Errors.h`. The `.c` also uses `<stdio.h>` for the file and printing, `<time.h>` for the clock, and `<string.h>` for `strcpy`, `strchr` and `strcspn`.

Changed on 06-11-2026: the log is no longer an in-memory queue. It is a permanent CSV file. Nothing is malloc'd, so there is no struct and no free function.

## What it is

A text file, `data/activity.csv`, with one line per action. Every add, delete, edit, undo, budget change and budget alert appends one line. The file is never cleared, so the history survives every restart.

Real-life picture: a shop's paper logbook. Every event gets a new line at the bottom with the date and time. Nobody rips pages out. To see what happened recently, you read the last few lines.

The dashboard shows the last 5 lines, and the log screen shows the last 10.

## The file

One line per action, three columns, no header line:

```
06-11-2026 14:05,ADD,Added #7 Food 850.00 on 12-10-2026
06-11-2026 14:07,DELETE,Deleted #4 Rent 1200.00
06-11-2026 14:09,UNDO,Undid delete of #4
```

| Column | Example | Meaning |
|---|---|---|
| date and time | `06-11-2026 14:05` | When it happened, `DD-MM-YYYY HH:MM`, 16 characters. Stored as text, so printing needs no conversion |
| action | `ADD` | One word: `ADD`, `DELETE`, `EDIT`, `UNDO`, `BUDGET` or `ALERT` |
| text | `Added #7 Food 850.00` | The message Tracker built |

Why the text is the last column: a note or category could put a comma inside the message. Only the first two commas split the columns, so everything after the second comma is the text, commas and all.

## The header (already written)

| Item | Value | What it is for |
|---|---|---|
| Include guard | `ACTIVITYLOG_H` | Same as every header |
| Include | `Errors.h` | The status codes. `<time.h>` is only needed in the `.c` |
| `LOG_FILE` | `"data/activity.csv"` | One place for the path |
| `LOG_TEXT` | 96 | The longest message, 95 characters plus `'\0'` |
| `LOG_LINE` | 128 | One whole file line: 16 + 6 + 95, two commas, `'\n'`, `'\0'` fit with room to spare |
| `LOG_SHOW_MAX` | 10 | The most lines `logPrintLast` keeps and shows |
| New code in `Errors.h` | `FILE_ERROR` 108 | `fopen` failed, usually because the `data` folder is missing |
| New code in `Errors.h` | `INVALID_NUMBER` 109 | `logPrintLast` got a `k` below 0 (added by Abdullah) |

Removed: `LE`, `AL`, `LOG_CAP`, `logUpdateCSV` and `logFree`.

## Functions

| Function | Returns |
|---|---|
| `int logPush(const char* action, const char* text)` | `SUCCESS`, `PARAMETER_NOT_FOUND` if either is NULL, `FILE_ERROR` |
| `int logPrintLast(int k)` | `SUCCESS`, `INVALID_NUMBER` if `k` is below 0 |

### 1. logPush

Need: called once after every action Tracker does.
Steps:
Check `action` and `text`. Return `PARAMETER_NOT_FOUND` if either is NULL.
Get the time: `time(NULL)` gives a `time_t`, `localtime` turns it into a `struct tm`.
If `localtime` returns NULL, use `00-00-0000 00:00`. Otherwise write the time into a `char` array of 17 with `strftime` and the format `%d-%m-%Y %H:%M`.
Open `LOG_FILE` with `fopen` in `"a"` mode. Append mode creates the file if it is missing and always writes at the end, so old lines are never touched.
If `fopen` returns NULL, return `FILE_ERROR`.
Write one line with `fprintf`: the time, a comma, the action, a comma, the text, then `'\n'`. Use `%.95s` for the text so a long message is cut, not overflowed.
Close the file with `fclose`.
Return `SUCCESS`.

Opening and closing on every push means a crash never loses a line that was already written.

### 2. logPrintLast

Need: the dashboard (k = 5) and the log screen (k = 10).
Idea: the file is read from the top, but only the last k lines are wanted. Keep a small array of `LOG_SHOW_MAX` lines and write each new line over the oldest one. When the file ends, the array holds the last k lines. This array is a circular queue.

Real-life picture: a whiteboard with 10 rows. You copy each new line into the next row, and after row 10 you go back to row 1 and write over it. When you stop, the board has the 10 newest lines.

Steps:
If `k` is below 0, return `INVALID_NUMBER`. If `k` is 0, print nothing and return `SUCCESS` (this also avoids `% 0`). If `k` is more than `LOG_SHOW_MAX`, use `LOG_SHOW_MAX`.
Open `LOG_FILE` in `"r"` mode. If `fopen` returns NULL, the file does not exist yet (first run). Print `-NO ACTIVITY YET-` and return `SUCCESS`.
Make a local 2D `char` array: `LOG_SHOW_MAX` rows of `LOG_LINE`. Keep `total = 0`, the number of lines read.
Loop `fgets` into row `total % k`, then add 1 to `total`, until `fgets` returns NULL.
Close the file.
If `total` is 0, print `-NO ACTIVITY YET-` and return `SUCCESS`.
The oldest kept line is at row `total % k` when `total >= k`, otherwise at row 0. The number of lines to print is the smaller of `total` and `k`.
Print them in order, moving one row on each time and wrapping back to row 0 after row `k - 1` (`% k` again).
Each line already ends with `'\n'` from `fgets`, so print it with `%s` and no extra newline. To print in your table style instead, split the line at the first two commas.
Return `SUCCESS`.

Walk-through with k = 3 and 5 lines in the file:

| Line read | Goes to row | Rows after |
|---|---|---|
| 1 | 0 | 1, -, - |
| 2 | 1 | 1, 2, - |
| 3 | 2 | 1, 2, 3 |
| 4 | 0 | 4, 2, 3 |
| 5 | 1 | 4, 5, 3 |

`total` is 5, so the oldest kept row is `5 % 3 = 2`. Print rows 2, 0, 1: lines 3, 4, 5.

## How Tracker uses it

Build the message with `snprintf` into a local `char` array of `LOG_TEXT`, then call `logPush` with the action word and that array.

| Action | Call |
|---|---|
| Add | `logPush("ADD", "Added #7 Food 850.00 on 12-10-2026")` |
| Delete | `logPush("DELETE", "Deleted #4 Rent 1200.00")` |
| Edit | `logPush("EDIT", "Edited #7: 850.00 to 900.00")` |
| Undo | `logPush("UNDO", "Undid add of #9")` |
| Budget | `logPush("BUDGET", "Budget for Food set to 5000.00")` |
| Alert | `logPush("ALERT", "Food reached 80% of its budget")` |

If `logPush` returns `FILE_ERROR`, the action itself still happened. Print a short warning and carry on.

Storage does not touch `activity.csv`. ActivityLog is the only module that reads or writes it.

## Watch-outs

- The `data` folder must exist. `fopen` creates files, not folders. Create `data/` in the project, the same folder Storage uses.
- Never put `'\n'` inside a message. It would split one entry into two lines.
- Always `fclose` before returning, on every path that opened the file.
- Do not open the file in `"w"` mode. That empties it and loses the whole history.
- `fgets` stops at `LOG_LINE - 1` characters. A longer line would be read as two, so keep the `%.95s` limit in `logPush`.

## Write order

1. Add `FILE_ERROR` 108 to `Errors.h`. Done.
2. `ActivityLog.h`. Done.
3. `logPush`, then open `data/activity.csv` in a text editor to check the lines. Done.
4. `logPrintLast`. Done.

As written: each line is printed as `| TIME - ... | ACTION - ... | TEXT - ... |`. The newline (`\r\n`) is removed with `strcspn`, then `strchr` finds the first two commas and puts `'\0'` there. A line with no comma prints as `| line |`. All tests below passed on 06-11-2026.

## Tests (scratchpad, not the project)

`LOG_FILE` is a relative path, so it is opened from the folder the program runs in. Run the test from the scratchpad with its own `data/` folder there, and the real log stays clean. Delete that test file before each run.

| Test | Expect |
|---|---|
| NULL `action` or NULL `text` | `PARAMETER_NOT_FOUND`, nothing written |
| Push into a missing folder | `FILE_ERROR` |
| Print with no file | `-NO ACTIVITY YET-`, `SUCCESS` |
| Push 1, print 5 | Prints that 1 line |
| Push 3, print 2 | Prints lines 2 and 3, in that order |
| Push 12, print 10 | Prints lines 3 to 12 |
| Print 50 | Same as 10 |
| Print 0 | Prints nothing, `SUCCESS` |
| Print -1 | `INVALID_NUMBER` |
| Message with a comma | Stays one line, text keeps the comma |
| 200-character message | Cut to 95 characters, one line |
