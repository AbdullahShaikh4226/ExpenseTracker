# main.c implementation

Status: done and tested 14-11-2026, written by Claude from this plan. Section 9 has the results. File: `src/main.c`. It has no header.
This plan follows the artifact's main.c section as changed on 14-11-2026: the numbered menu moved into Utility, and `main.c` is three calls.

## 0. Before main.c

| Needed | State |
|---|---|
| Tracker: `trackerInit`, `trackerFree` | Planned in `tracker.md` |
| Utility: `utilityRun`, `printError` | Planned in `utility.md` |
| The `data/` folder | Exists |
| Every other module | Done, or planned in its own file |

## 1. What main.c does

It starts the program, hands control to the prompt, and closes the program. Nothing else.

Real-life picture: a shop owner. In the morning the owner unlocks the shop and brings out the books (`trackerInit`). All day the assistant serves customers (`utilityRun`). In the evening the owner puts the books away and locks up (`trackerFree`). The owner does not serve anyone.

If you find yourself writing a command, a list walk or a total in `main.c`, it belongs in Utility or Tracker.

## 2. What goes in the file

| Part | Content |
|---|---|
| Includes | `<stdio.h>`, `"Tracker.h"`, `"Utility.h"`. Nothing else: `Tracker.h` brings every module |
| Function | `int main(void)`. No `argc` or `argv`, the program takes no arguments |
| Variables | `Tracker t;`, `int bad;`, `int status;`. All local. No globals |
| Returns | 0 if the program ran and closed normally, 1 if it could not start |

## 3. main step by step

| Step | Does | If it fails |
|---|---|---|
| 1 | `status = trackerInit(&t, &bad)` | `printError(status)`, print `The tracker could not start`, `return 1`. `trackerInit` has already freed whatever it loaded, so do not call `trackerFree` |
| 2 | If `bad` is above 0, print `Skipped N damaged lines in the data files` | — |
| 3 | `utilityRun(&t)` | It only fails for a NULL pointer, which cannot happen here |
| 4 | `status = trackerFree(&t)` | `FILE_ERROR`: `printError(status)`, then `The last changes may not be saved` |
| 5 | Print `Saved. Bye` when step 4 gave `SUCCESS`, then `return 0` | — |

Check each status with `!= SUCCESS`. `SUCCESS` is 0, so a plain `if(trackerInit(...))` is true on failure.

Every path that passed step 1 reaches step 4. `exit`, Ctrl+Z and the end of a redirected file all return from `utilityRun` the normal way, so the data is saved and every node is freed exactly once.

## 4. What must not be in main.c

| Not here | Where it lives |
|---|---|
| `fgets`, `scanf`, `getchar` | Input |
| The prompt, commands, `help`, `man`, error text | Utility |
| Anything that changes a list, a total, the undo stack or a file | Tracker |
| `exit()` | Nowhere. The program ends by returning from `main` |
| Global variables | Nowhere. `Tracker t` is local and passed as `&t` |

## 5. Old menu and new commands

`main.c` used to hold this menu. Each choice is now a Utility command:

| Old menu choice | New command |
|---|---|
| 1 Add expense | `add` |
| 2 Delete / Edit | `del`, `edit` |
| 3 View all | `list`, `list -r` |
| 4 Filter / Search | `filter cat`, `filter date`, `filter amt`, `search` |
| 5 Undo | `undo` |
| 6 Set budget | `budget`, `cats` |
| 7 Dashboard | `dash`, `months` |
| 8 Predictions | `predict` |
| 9 Activity log | `log` |
| 0 Save and exit | `exit` |

## 6. Building and running

| Step | Command or rule |
|---|---|
| Make the build folder once | `mkdir build` |
| Build | `gcc -std=c11 -Wall -Wextra -g -Iinclude src/*.c -o build/tracker.exe -lm` |
| Run | `build\tracker.exe`, from the project folder |
| Why from the project folder | The data paths are relative (`data/expenses.csv`). Started from inside `build/`, the program looks for `build/data/` and every save gives `FILE_ERROR` |
| Before the first full build | `include/stack.h` does not compile, but nothing includes it; delete it. (`src/Date.o` and `src/ExpenseList.o` were deleted on 14-11-2026) |
| Only one `main` | `tests/tests.c` has its own `main`, so it is never built together with `src/main.c` |

## 7. Tests

| Test | Expect |
|---|---|
| First run, no CSV files, type `exit` | The welcome line, `Saved. Bye`, and both CSV files now exist with only their header lines |
| `add 250 Food lunch`, `exit`, run again, `list` | The expense is there with the same ID |
| Put a damaged line in `expenses.csv`, run | `Skipped 1 damaged lines in the data files`, and the good rows load |
| Rename `data/`, run, `add 250 Food`, `exit` | The add prints the `FILE_ERROR` warning; at exit `The last changes may not be saved` |
| Ctrl+Z then Enter at the prompt | `Saved. Bye`, and the data is saved |
| `build\tracker.exe < commands.txt` with no `exit` at the end | Ends cleanly and saves |
| `echo %ERRORLEVEL%` after a normal run | 0 |

## 8. Build order

1. Write `main.c` with steps 1, 2, 4 and 5 only. It starts, loads, saves and stops. This proves Tracker and Storage work together.
2. Add step 3 once `utilityRun` exists with `help` and `exit`.
3. Nothing more changes in `main.c` after that. Every new feature goes into Utility or Tracker.

## 9. As written (14-11-2026)

`src/main.c` is 41 lines, 0 warnings, and follows sections 2 and 3 exactly: includes `<stdio.h>`, `Tracker.h`, `Utility.h`; locals `Tracker t`, `int bad`, `int status`; the five steps with the messages from section 3. No other file was changed, and no bug turned up.

- The full build `gcc -std=c11 -Wall -Wextra -g -Iinclude src/*.c -o build/tracker.exe -lm` works with 0 warnings. `build/` was created for it.
- `src/Date.o`, `src/ExpenseList.o` and `include/stack.h` were left in place at first; the two `.o` files were deleted later on 14-11-2026 at Abdullah's request, `stack.h` is still there. They do not get in the way, because `src/*.c` does not match `.o` files and nothing includes `stack.h`, but they can still be deleted.

Tests: a copy of `tracker.exe` was run in the scratchpad folder `mainT`, which has its own `data/`, so the real `data/` folder was never used.

| Test (section 7) | Result |
|---|---|
| First run, no CSV files, `exit` | Welcome line, `Saved. Bye`, both CSV files made with only their header line |
| `add 250 Food lunch`, `exit`, run again, `list` | ID 1 is back |
| A damaged line in `expenses.csv` | `Skipped 1 damaged lines in the data files`; the next save writes the file without it |
| `data/` renamed | The add prints the `FILE_ERROR` warning; at exit `The last changes may not be saved`; exit code 0 |
| Empty input (Ctrl+Z at once) | `Saved. Bye` |
| A command file without `exit` | Ends by itself and saves the add |
| `echo %ERRORLEVEL%` in cmd.exe | 0 |
| Extra: `malloc` made to fail at call 1, 2, 3, 4, 6 or 9 while loading (`wrapfail.c`) | `Error 100 MEM_ALLOCATION_FAIL`, `The tracker could not start`, exit code 1, 0 blocks leaked, `expenses.csv` byte for byte unchanged |
| Extra: the 120-line Utility command script through the real `main` | Same output as with the test driver, 0 blocks leaked |

Not tested: typing at a real keyboard (all input came from files and pipes).

Rebuilt 14-11-2026 21:57 on request: all 12 `src/*.c` compile with 0 warnings each (gcc 6.3.0, MinGW). `build/tracker.exe` was deleted, then made again from a clean start (184,802 bytes). No source had changed since the first build. Smoke test on a copy in the scratchpad (`smoke`): `help`, `add`, `budget` (with the 83% warning), `list`, `dash`, `undo`, `error 108` and `exit` all worked, and `expenses.csv` was saved.
