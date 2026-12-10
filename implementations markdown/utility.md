# Utility implementation (command prompt)

Status: done and tested 14-11-2026, written by Claude from this plan. Section 12 lists what differs from it. Files: `include/Utility.h` and `src/Utility.c` (Abdullah's name for the module).
This is the detailed plan. It replaces the short outline written earlier the same day and uses the names from `input.md` and `tracker.md`. Section 2 lists what changed from that outline and from the artifact.

## 0. Before Utility

| Needed | State |
|---|---|
| `Errors.h`: `UNKNOWN_COMMAND` 111 | New. An unknown first word, or `man` of a command that does not exist |
| `Errors.h`: `END_OF_INPUT` 112 | New, added with Input |
| Input (`readLine`, `readText`, `readAmount`, `readDate`, `readYesNo`, `cleanText`, `textToInt`, `textToAmount`) | Planned in `input.md` |
| Tracker (at least `trackerInit`, `addExpense`, `checkMonthRollover`, `trackerFree`) | Planned in `tracker.md` |

## 1. What Utility does

There is no numbered menu and no GUI. The program opens a prompt like a Linux terminal, and the user types whole commands:

```
expense> add 250 Food lunch with team
Added  | ID - 14 | DATE - 14-11-2026 | CATEGORY - Food | AMOUNT - 250.00 | NOTE - lunch with team |
expense> del 99
Error 102 ID_NOT_FOUND: no expense has this ID, type list to see the IDs
expense> man filter
expense> error 108
expense> exit
```

Utility reads each line, works out which command it is, checks the words after it, calls one Tracker or list function, and prints any failure as words.

Real-life picture: the old menu is a vending machine. You press 1, then answer one question at a time. The prompt is a shop assistant. You say the whole thing in one sentence, and `help` answers "what can you do?".

| | Before (numbered menu in main.c) | After (Utility prompt) |
|---|---|---|
| The user types | `1`, then one value per prompt | One line: `add 250 Food lunch` |
| Help | None | `help` lists the commands, `man <cmd>` explains one |
| A failure shows | `Error 102` | `Error 102 ID_NOT_FOUND: no expense has this ID...` |
| `main.c` | The menu loop and the switch | Three calls (see `main.md`) |

## 2. Changes from the outline and the artifact

| Before | Plan | Why |
|---|---|---|
| Static `readWholeInt`, `readWholeAmount` in Utility | Input's `textToInt`, `textToAmount` | One set of number rules for typed commands and for prompts |
| `splitWords` cuts up to 6 words at once | It is called twice: once for the command word, then again by the command for exactly the words it needs | `add 250 Food lunch with team`: cutting 6 words would break the note into pieces. Each command knows how many words it wants; what is left stays whole |
| `UTIL_MAX_WORDS 6` | `UTIL_MAX_WORDS 3` | No command needs more than 3 words after its name (`filter date <from> <to>`) |
| `list` calls `printForward` | `list` prints full rows by walking the list in Utility. A new `links` command calls `printForward` and `printBackward` | `printForward` prints only `HEADER <=> 250.00 <=> NULL`. That shows the linked list for the demo, but it is not a usable list of expenses |
| One long `runCommand` | `runCommand` only picks; each command has its own small static function | A 300-line `if` chain is hard to read and to fix |
| (not said) | `checkMonthRollover` before every command | `t->today` stays right if the program runs past midnight |
| (not said) | `FILE_ERROR` from Tracker = done but not saved | Utility prints the result and then the warning |

## 3. Utility.h

Includes: the guard, then `Tracker.h` (which brings every module and `Errors.h`). `Input.h`, `<stdio.h>`, `<string.h>` and `<stdlib.h>` go only in the `.c` file.

| Define | Value | Why |
|---|---|---|
| `UTIL_PROMPT` | `"expense> "` | The prompt text |
| `UTIL_LINE` | 256 | The longest command line, the same as `INPUT_LINE` |
| `UTIL_MAX_WORDS` | 3 | The most words any command cuts after its name |

| Prototype | Returns |
|---|---|
| `int utilityRun(Tracker *t)` | `SUCCESS` when the user types `exit` or the input ends. `PARAMETER_NOT_FOUND` if `t` is NULL |
| `int printError(int code)` | Prints one line for the code. `INVALID_NUMBER` if the code is not in the table |
| `int printErrorList(void)` | Prints every code. `SUCCESS` |
| `int printHelp(void)` | Prints every command with its summary. `SUCCESS` |
| `int printManual(const char *command)` | Prints one command's manual page. `PARAMETER_NOT_FOUND` if NULL, `UNKNOWN_COMMAND` if there is no such command |

`printError` is public because `main.c` needs it when `trackerInit` fails.

## 4. The two tables in Utility.c

Both are `static const` arrays at the top of the file. Count the rows with `sizeof(TABLE) / sizeof(TABLE[0])`: the size of the whole array divided by the size of one row. Adding a row then needs no other change.

### The error table

A small struct: `int code`, `const char *name`, `const char *text`.

| Code | Name | Text |
|---|---|---|
| 0 | `SUCCESS` | it worked |
| 100 | `MEM_ALLOCATION_FAIL` | out of memory, the action was not done |
| 101 | `PARAMETER_NOT_FOUND` | a required value was missing, this is a bug in the program |
| 102 | `ID_NOT_FOUND` | no expense has this ID, type list to see the IDs |
| 103 | `CATEGORY_NOT_FOUND` | no category has this name, type cats to see them |
| 104 | `INVALID_AMOUNT` | the amount must be above 0 |
| 105 | `MONTH_NOT_FOUND` | there are no expenses in that month |
| 106 | `INVALID_DATE` | not a real date, write it as DD-MM-YYYY |
| 107 | `STACK_EMPTY` | nothing to undo |
| 108 | `FILE_ERROR` | a file could not be opened or saved, check the data folder |
| 109 | `INVALID_NUMBER` | the number is out of range |
| 110 | `NOT_ENOUGH_DATA` | not enough data yet for this prediction |
| 111 | `UNKNOWN_COMMAND` | unknown command, type help |
| 112 | `END_OF_INPUT` | the input ended |

`printError(108)` prints `Error 108 FILE_ERROR: a file could not be opened or saved, check the data folder`.
`printErrorList` prints one row per code: `| CODE - 108 | NAME - FILE_ERROR | a file could not be ... | `.
Every new code in `Errors.h` needs a row here.

### The command table

A small struct: `const char *name`, `const char *usage`, `const char *summary`, `const char *manual`.

| Name | Usage | Summary |
|---|---|---|
| `add` | `add <amount> <category> [note]` or `add` | add an expense |
| `del` | `del <id>` | delete an expense |
| `edit` | `edit <id>` | change an expense |
| `list` | `list` or `list -r` | show every expense, `-r` newest first |
| `filter` | `filter cat <name>`, `filter date <from> <to>`, `filter amt <min> <max>` | show some expenses |
| `search` | `search <text>` | find expenses by their note |
| `undo` | `undo` | take back the last add, delete or edit |
| `budget` | `budget <category> <amount>` | set a monthly budget, 0 removes it |
| `cats` | `cats` | show the categories and budgets |
| `months` | `months` | show the total of every month |
| `dash` | `dash` | show the dashboard |
| `predict` | `predict` | show the predictions |
| `log` | `log [count]` | show the last actions, 10 at most |
| `links` | `links` | show the linked list forward and backward |
| `error` | `error [code]` | explain an error code, or list them all |
| `help` | `help` | show this list |
| `man` | `man <command>` | explain one command |
| `clear` | `clear` | clear the screen |
| `exit` | `exit` | save and leave |

`printHelp` prints the name and the summary of each row, padded so the summaries line up (`%-8s`).

The manual text of each command follows the shape of a Linux man page, written as one string with `\n` inside:

```
NAME
    filter - show some expenses
USAGE
    filter cat <name>
    filter date <from> <to>
    filter amt <min> <max>
DESCRIPTION
    cat   every expense of one category, upper or lower case does not matter
    date  every expense from one date to another, both included, DD-MM-YYYY
    amt   every expense from one amount to another
EXAMPLES
    filter cat Food
    filter date 01-11-2026 14-11-2026
    filter amt 100 500
```

`printManual` prints NAME and USAGE from the table's `name`, `summary` and `usage`, then the `manual` string, which holds DESCRIPTION and EXAMPLES. Write every page this way, so no text is typed twice.

## 5. Static helpers in Utility.c

| Helper | Gives | Does |
|---|---|---|
| `splitWords(line, words, max, &rest)` | The number of words found, 0 to `max` | See the steps below |
| `findCommand(name)` | The row number in the command table, or -1 | Walks the table with `strEqualIgnoreCase` |
| `printUsage(name)` | nothing | Prints `usage: ` and the row's usage text. Used whenever the words after a command are wrong |
| `showExpense(node)` | nothing | Prints one row: `| ID - 14 | DATE - 14-11-2026 | CATEGORY - Food | AMOUNT - 250.00 | NOTE - lunch | `. The date goes through `dateToText` |
| `report(status)` | nothing | `SUCCESS`: prints nothing. `FILE_ERROR`: `printError`, then `The change is kept in memory but was not saved`. Any other code: `printError(status)` |
| `runCommand(t, command, rest)` | 1 to leave the loop, 0 to go on | The `if` / `else` chain. See section 7 |
| One function per command: `cmdAdd`, `cmdDelete`, `cmdEdit`, `cmdList`, `cmdFilter`, `cmdSearch`, `cmdBudget`, `cmdLog`, `cmdError`, `cmdMan` | A status code | See section 6. `END_OF_INPUT` means the user ended the input inside a prompt |

Commands with no words (`undo`, `cats`, `months`, `dash`, `predict`, `links`, `help`, `clear`) are one call each, so they stay inside `runCommand`.

### splitWords step by step

It cuts words out of `line` by writing `'\0'` after each one, the same idea as cutting a CSV row in Storage.

| Step | Does |
|---|---|
| 1 | Start a pointer `p` at `line`, count 0 |
| 2 | While the count is below `max`: skip spaces. If `p` is at the end (`'\0'`), stop |
| 3 | `words[count] = p`, count goes up by 1 |
| 4 | Move `p` forward to the next space or the end. If it is a space, write `'\0'` there and move one more |
| 5 | After the loop: skip spaces again. `*rest = p`: everything that was not cut, or an empty string |

`"add   250 Food lunch with team"` with `max` 1 gives `words[0] = "add"` and `rest = "250 Food lunch with team"`.
That rest with `max` 2 gives `"250"`, `"Food"` and `rest = "lunch with team"`.

## 6. The commands in detail

Every command function gets `t` and `rest` (the text after the command word). Wrong words: call `printUsage` and return `SUCCESS`, because nothing went wrong in the program.

### add

| Step | Does |
|---|---|
| 1 | `rest` empty: prompt mode. `readAmount("Amount: ")`, `readText("Category: ", cat, 24, 1)`, `readText("Note (Enter for none): ", note, 64, 0)`, `readDate("Date (Enter for today): ", t->today, &date)`. Any `END_OF_INPUT` is returned |
| 2 | `rest` not empty: `splitWords(rest, words, 2, &note)`. Fewer than 2 words, or `textToAmount(words[0])` is 0: usage. The date is `t->today` |
| 3 | `cleanText` the category and the note. A category longer than 23 characters: print `Category too long, 23 characters at most` and stop |
| 4 | `addExpense(t, amount, cat, note, date)` |
| 5 | `SUCCESS` or `FILE_ERROR`: print `Added ` and `showExpense(t->expenses.result)`. Then `report(status)` |

On the command line a category is one word. For `Eating out`, type `add` alone and answer the prompts.

### del

| Step | Does |
|---|---|
| 1 | One word that passes `textToInt`, nothing after it. Otherwise usage |
| 2 | `findById(&t->expenses, id)`. On failure `report` it and stop |
| 3 | `showExpense(t->expenses.result)`, then `readYesNo("Delete this expense? (y/n) ")` |
| 4 | No: print `Nothing deleted`. Yes: `deleteExpense(t, id)`. On `SUCCESS` print `Deleted #14. Type undo to bring it back`. Then `report(status)` |

### edit

| Step | Does |
|---|---|
| 1 | The same checks as `del`, then `findById` and `showExpense` |
| 2 | Copy the node's amount, category, note and date into local variables: these are the starting values |
| 3 | For each field, `readLine` with the old value in the prompt: `Amount [250.00]: `. An empty line keeps the old value. Otherwise check the text (`textToAmount`; `cleanText` and a length check; `parseDate`, not after today) and ask again while it is wrong |
| 4 | `readYesNo("Save the changes? (y/n) ")`. No: print `Nothing changed` |
| 5 | Yes: `editExpense(t, id, amount, cat, note, date)`. Print `Changed ` and the row, then `report(status)` |

Step 3 is three small loops of the same shape. If they grow, make one static function for each field.

### list

| Words | Does |
|---|---|
| none | Walk from `t->expenses.HEAD` with `NEXT`, `showExpense` each: oldest first |
| `-r` | Walk from `TAIL` with `PREV`: newest first |
| an empty list | Print `-NO EXPENSES YET-` |
| anything else | usage |

Utility only reads the list here. It never changes a pointer.

### filter

`splitWords(rest, words, 3, &extra)`. The first word picks the kind. Anything left in `extra` is a usage error.

| Kind | Needs | Calls |
|---|---|---|
| `cat` | 1 more word | `filterCategory(&t->expenses, words[1])` |
| `date` | 2 more words, both pass `parseDate` | `filterRange(&t->expenses, from, to)`. If `from` is after `to` (compare `dateKey`), swap them first |
| `amt` | 2 more words | `filterAmount(&t->expenses, min, max)`. The word `0` is allowed for `min`; any other word must pass `textToAmount`. Swap if `min` is above `max` |

### search

`rest` empty: usage. Otherwise `searchNote(&t->expenses, rest)`. The whole rest is the text to find, so `search lunch with` works.

### budget

| Step | Does |
|---|---|
| 1 | `splitWords(rest, words, 2, &extra)`. Needs exactly 2 words. The amount is the word `0`, or passes `textToAmount` |
| 2 | `cleanText` the category, check its length |
| 3 | `setBudget(t, cat, amount)`. On `SUCCESS` print `Budget for Food set to 5000.00`, or `Budget for Food removed` for 0. Then `report(status)` |

### log

No word: `logPrintLast(10)`. One word that passes `textToInt`: `logPrintLast(k)`. Anything else: usage. `report` the status, so a count below 0 prints `INVALID_NUMBER`.

### error

No word: `printErrorList()`. One word that passes `textToInt`: `printError(code)`; if that returns `INVALID_NUMBER`, print `No error code 999`. Anything else: usage.

### man

No word: usage. One word: `printManual(word)`; on `UNKNOWN_COMMAND` print `No manual entry for xyz`.

### The one-call commands

| Command | Calls |
|---|---|
| `undo` | `undoLast(t)`. `STACK_EMPTY`: print `Nothing to undo`. `SUCCESS`: print `Undone`. Otherwise `report` |
| `cats` | `catPrint(&t->categories)` |
| `months` | `monthPrint(&t->months)` |
| `dash` | `drawDashboard(t)` |
| `predict` | `printPredictions(&t->expenses, &t->categories, &t->months, t->today)` |
| `links` | `printForward(&t->expenses)`, then `printBackward(&t->expenses)` |
| `help` | `printHelp()` |
| `clear` | `system("cls")`. This is the Windows command; on Linux it is `clear` |
| `exit` | Return 1 from `runCommand` |

## 7. runCommand and utilityRun

### runCommand(t, command, rest)

| Step | Does |
|---|---|
| 1 | An `if` / `else if` chain on `command` with `strEqualIgnoreCase`, one branch per row of the command table |
| 2 | Each branch calls its function and keeps the status |
| 3 | No branch matched: print `Unknown command 'xyz'. Type help` and return 0 |
| 4 | Status is `END_OF_INPUT`: return 1, the same as `exit` |
| 5 | `exit`: return 1. Everything else: return 0 |

A table of function pointers would be shorter, but it is a new idea for this project. Keep the chain.

### utilityRun(t)

| Step | Does |
|---|---|
| 1 | `t` NULL: `PARAMETER_NOT_FOUND` |
| 2 | Print the welcome line once: `Expense Tracker. Type help to see the commands` |
| 3 | Loop. First `checkMonthRollover(t)` |
| 4 | `readLine(UTIL_PROMPT, line, UTIL_LINE)`. On `END_OF_INPUT` print a newline and leave the loop |
| 5 | `splitWords(line, words, 1, &rest)`. 0 words (an empty line): go round again |
| 6 | `runCommand(t, words[0], rest)`. If it returns 1, leave the loop |
| 7 | After the loop: return `SUCCESS`. `main.c` then calls `trackerFree`, which saves |

## 8. Rules

- **Input reads the keyboard.** Utility never calls `fgets` or `scanf`.
- **Utility never changes a list.** It reads them to print, and calls one Tracker function to change anything.
- **Every piece of text goes through `cleanText`** before it reaches Tracker, so a comma can never break the CSV.
- **Commands ignore case.** `ADD`, `Add` and `add` are the same.
- **Wrong words change nothing.** They print the usage line.
- **Never call `exit()`.** Return 1 from `runCommand`, so `main.c` reaches `trackerFree`.
- **Check a status with `== SUCCESS`.** `if(textToInt(...))` is fine, because that is a yes/no function.

## 9. Watch-outs

| Problem | Rule |
|---|---|
| A bare number such as `250` | It is an unknown command. Error lookups are `error 104` |
| `rest` points into `line` | Do not read the next line before the command is finished: `readLine` in prompt mode needs its own buffer, not `line` |
| `words[i]` are pointers into the same buffer | Copy the category and note into their own arrays (`char cat[24]`, `char note[64]`) before `cleanText`, because trimming moves the text |
| `t->expenses.result` after `showExpense` | Still the same node, but any later `findById` replaces it. Read it right after the call that set it |
| Ctrl+Z on Windows | Ends the input. It is treated as `exit`, so the data is saved |
| `system("cls")` | Needs `<stdlib.h>`. It is the one place the program depends on Windows |

## 10. Tests (in the scratchpad, input from a file)

Run the built program as `tracker.exe < commands.txt` in a folder with its own `data/`, and read the output.

| Input | Expect |
|---|---|
| `help`, `HELP` | The command list, twice |
| `man filter`; `man xyz`; `man` | The filter page; `No manual entry for xyz`; the usage line |
| `error`; `error 108`; `error 999`; `error abc` | Every code; one line for 108; `No error code 999`; usage |
| `foo`; `250`; an empty line; a line of spaces | `Unknown command` twice, then just the prompt twice |
| `add 250 Food lunch with team` | A row with the note `lunch with team` |
| `add 250   Food` (several spaces) | Added, the note is empty |
| `add abc Food`; `add 250`; `add -5 Food` | The usage line each time, nothing added |
| `add 250 Food a, b` | The note is `a; b` |
| `add`, then `250`, `Eating out`, an empty line, an empty line | Added with category `Eating out`, no note, today's date |
| `del 7x`; `del`; `del 99` | Usage twice; then `Error 102 ID_NOT_FOUND...` |
| `del 1`, `n`; `del 1`, `y`; `undo` | `Nothing deleted`; `Deleted #1...`; `Undone`, and the row is back |
| `undo` on a fresh start | `Nothing to undo` |
| `edit 1`, Enter, Enter, Enter, Enter, `y` | The row is the same |
| `edit 1`, `300`, Enter, Enter, `01-11-2026`, `y` | New amount and date, same ID, sorted place |
| `list`; `list -r`; `list x` | Oldest first; newest first; usage |
| `filter cat food`; `filter date 14-11-2026 01-11-2026`; `filter amt 0 500`; `filter cat` | Rows; rows (dates swapped); rows; usage |
| `budget Food 5000`; `budget Food 0`; `budget Food` | Set; removed; usage |
| `log`; `log 3`; `log -1` | 10 lines at most; 3; `Error 109 INVALID_NUMBER...` |
| `exit`; and a file that ends without `exit` | Both leave cleanly and the data is saved |

## 11. Build order

1. Add `UNKNOWN_COMMAND` 111 to `Errors.h`.
2. `Utility.h`.
3. The error table, `printError`, `printErrorList`. They need nothing else, so test them first.
4. The command table with `help`, `error` and `exit` rows only; `findCommand`, `printUsage`, `printHelp`, `printManual`.
5. `splitWords`. Test it alone on lines with many spaces.
6. `utilityRun` and `runCommand` with `help`, `man`, `error`, `clear`, `exit`. This is a program that runs.
7. `showExpense`, `report`, `cmdAdd`, `cmdList`. With `addExpense` in Tracker this is the first useful program.
8. One command at a time, each with its table row and manual page, as its Tracker function is finished: `del`, `undo`, `budget`, `cats`, `edit`, `filter`, `search`, `months`, `dash`, `predict`, `log`, `links`.

Not covered: a date on the one-line `add` (use `add` alone for another date), command history with the arrow keys, and suggesting the closest command for a typo.

## 12. As written (14-11-2026)

`Utility.h` is 34 lines and `Utility.c` 840, most of it the two tables, with 0 warnings. `UNKNOWN_COMMAND` 111 was added to `Errors.h`, marked `// CHANGED FABLE`. No other file was changed.

| Plan | As written | Why |
|---|---|---|
| `filter cat <name>` calls `filterCategory` with the typed word | It looks the word up with `catFind` first and passes the stored spelling | **Bug found in testing:** `filterCategory` compares with `strcmp`, so `filter cat food` found nothing. Fixed in Utility so ExpenseList stays as it is |
| `edit` asks "Save the changes?" | If every value was kept, it prints `Nothing changed` and stops | **Found in testing:** an unchanged edit pushed an undo step and logged `#1 Food 250.00 -> Food 250.00` |
| The note in `edit`: Enter keeps it | Enter keeps it, `-` clears it | There was no way to remove a note |
| (not said) | Static `readOneId` (the one number after `del` or `edit`), `wordToAmount` (`0` or an amount), `copyCategory` (length check and `cleanText`), `noWords` (usage when a no-word command gets words) | The same checks were needed in several commands |
| `list` | Also prints `N expenses` at the end | To see the count without counting rows |
| `undo` and the other one-call commands | Words after them print the usage line (`undo extra`) | Same rule as every other command |

Tests (scratchpad folder `utl`):
- **Setup.** `drv.c` is the three-call `main` from `main.md`. `gen.py` writes `commands.txt`, about 120 typed lines covering every row of section 10, and `wrap.c` counts allocations.
- **Results:**
  - **The whole script:** every command gave the expected output. `exit` stopped the loop, and the line after it never ran.
  - **Restart:** the data came back. Input ending inside an `add` prompt left cleanly and saved the add that was finished.
  - **No `data/` folder:** the add printed the `FILE_ERROR` warning, and exit printed `The last changes may not be saved`.
  - **A damaged CSV line:** `Skipped 1 damaged lines` was printed.
  - **Memory:** 0 blocks leaked, both for the script and for the Ctrl+Z run.
