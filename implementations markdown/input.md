# Input implementation

Status: done and tested 14-11-2026. Files: `include/Input.h` and `src/Input.c`. Claude wrote both from this plan at Abdullah's request; section 10 lists what differs from the plan.
This plan follows the artifact's Input section (6 functions) and the Utility plan (`utility.md`). Section 2 lists where it differs from the artifact, and why.

## 0. Before Input

| Needed | State |
|---|---|
| `Errors.h`: `END_OF_INPUT` 112 | New. The user pressed Ctrl+Z, so there is nothing more to read. Code 111 stays reserved for Utility's `UNKNOWN_COMMAND` |
| `parseDate`, `validateDate`, `dateKey` | Done |
| `strEqualIgnoreCase` | Done, in CategoryList (used by `readYesNo`) |

## 1. What Input does

Input is the only module that reads the keyboard. Each `read...` function does four things:
1. prints the prompt;
2. reads one whole line with `fgets`;
3. checks the line;
4. asks again until the answer is valid.

Utility gets each command line from Input. Tracker never includes Input, because the two sit on the same row of the "How the files fit" map.

Why not `scanf`: picture a cashier who leaves the last receipt on the counter, so the next customer picks it up as theirs.
- `scanf("%d")` reads `5` but leaves the Enter (`'\n'`) behind.
- The next `fgets` finds that leftover, returns an empty line straight away, and the prompt looks skipped.
- Reading whole lines with `fgets` never leaves anything behind.

## 2. Changes from the artifact

| Artifact said | Plan | Why |
|---|---|---|
| `readInt(prompt, min, max)` returns the number | `readInt(prompt, min, max, int *out)` returns a status | Numbers come back through `*out`. The status can also be `END_OF_INPUT` |
| `readAmount(prompt)` | `readAmount(prompt, double *out)` | Same reason |
| `readDate(prompt)` | `readDate(prompt, Date today, Date *out)` | Enter gives `today`. Passing `today` in makes the function testable, the same as in Predictor |
| `readYesNo(prompt)` | `readYesNo(prompt, int *out)` | Same reason |
| `readLine` returns 0 at end of input | It returns `END_OF_INPUT` | The same codes everywhere |
| `strtol` / `strtod` | `sscanf` with `"%d%n"` / `"%lf%n"`, plus a check that the whole text was read | The same check as in Storage, which you already know from `parseDate` |
| (not listed) | New: `readText`, `textToInt`, `textToAmount` | The category and note rules live in one place. Utility uses the two `textTo` checks instead of its own `readWholeInt` and `readWholeAmount` statics, so `add 250 Food` and the `add` prompts accept exactly the same amounts |

## 3. Input.h

Includes: the guard, `Errors.h` and `Date.h`. `<stdio.h>`, `<string.h>` and `CategoryList.h` go only in the `.c` file.

| Define | Value | Why |
|---|---|---|
| `INPUT_LINE` | 256 | Size of the line buffer, the same as `UTIL_LINE` |
| `INPUT_MAX_AMOUNT` | 10000000.0 | One crore. Rejects a typo like `25000000000` |

| Prototype | Returns | Kind |
|---|---|---|
| `int readLine(const char *prompt, char *buf, int size)` | `SUCCESS`, `PARAMETER_NOT_FOUND`, `END_OF_INPUT` | status |
| `int readInt(const char *prompt, int min, int max, int *out)` | the same, plus `INVALID_NUMBER` if `min > max` | status |
| `int readAmount(const char *prompt, double *out)` | `SUCCESS`, `PARAMETER_NOT_FOUND`, `END_OF_INPUT` | status |
| `int readDate(const char *prompt, Date today, Date *out)` | the same | status |
| `int readYesNo(const char *prompt, int *out)` | the same; `*out` is 1 for yes, 0 for no | status |
| `int readText(const char *prompt, char *buf, int size, int required)` | the same | status |
| `int cleanText(char *buf)` | `SUCCESS`, `PARAMETER_NOT_FOUND` | status |
| `int textToInt(const char *text, int *out)` | 1 if the whole text is one whole number, 0 if not | yes/no, like `parseDate` |
| `int textToAmount(const char *text, double *out)` | 1 if it is a valid amount, 0 if not | yes/no |

## 4. Static helper in Input.c

| Helper | Does |
|---|---|
| `eatRestOfLine()` | Reads with `fgetc(stdin)` until `'\n'` or `EOF`. It does the same job as the too-long-line part of Storage's `getRow` |

## 5. The functions step by step

**`readLine`**

| Step | Does |
|---|---|
| 1 | If `buf` is NULL or `size < 2`, return `PARAMETER_NOT_FOUND` |
| 2 | If there is a prompt, `printf` it, then call `fflush(stdout)`. Without the flush, the VS Code terminal can show the prompt only after the user has typed |
| 3 | `fgets(buf, size, stdin)`. If it returns NULL, return `END_OF_INPUT` |
| 4 | If there is no `'\n'` and it is not the end of input, the line was too long. Call `eatRestOfLine` so the next read starts on the next line, and keep the part that was read |
| 5 | Remove `"\r\n"` with `strcspn`, then return `SUCCESS` |

**`cleanText`**
- Turns every `,` into `;`.
- Removes spaces at the start and the end. For the start, find the first character that isn't a space and move the text left with `memmove`.
- Example: `"  lunch, office "` becomes `"lunch; office"`.

**`textToInt`**
- `sscanf(text, "%d%n", out, &used)` must return 1, and only spaces may come after `used`.
- `"7"` and `" 7 "` give 1. `"7x"`, `""` and `"abc"` give 0.

**`textToAmount`**
- Uses the same whole-text check with `%lf%n`.
- The amount must be above 0 and at most `INPUT_MAX_AMOUNT`.
- It may have at most 2 digits after the `.`: find the dot with `strchr` and count the digits after it. This matters because Storage saves with `%.2f`, so `12.345` would be rounded.

**`readInt`**
- If `out` is NULL, return `PARAMETER_NOT_FOUND`. If `min > max`, return `INVALID_NUMBER`.
- Loop:
  - call `readLine`, and pass `END_OF_INPUT` straight up if it comes back;
  - if `textToInt` succeeds and the number is from `min` to `max`, set `*out` and return `SUCCESS`;
  - otherwise print `Enter a whole number from <min> to <max>` and ask again.

**`readAmount`**
- The same loop, but it checks with `textToAmount`.
- The retry message is `Enter an amount above 0, at most 2 decimals`.

**`readDate`**
- The same loop. An empty line sets `*out = today`.
- Any other text must pass `parseDate` and must not be after `today` (compare with `dateKey`).
- The retry message is `Enter a date as DD-MM-YYYY, not in the future`.
- Rejecting future dates is a choice: Predictor already skips them, and the rule is easier to explain. Remove that one check to allow planned bills.

**`readYesNo`**
- Accepts `y`, `yes`, `n` or `no` in any case, compared with `strEqualIgnoreCase`.
- Anything else prints `Type y or n` and asks again.

**`readText`**
- Calls `readLine`, then `cleanText`.
- If `required` is 1 and the text is empty, prints `This cannot be empty` and asks again.
- The text is cut at `size - 1` characters. The caller passes 24 for a category and 64 for a note, the same sizes as in `EL`, so nothing is cut a second time later.

**End of input:** after Ctrl+Z, every `fgets` returns NULL straight away. Each loop passes `END_OF_INPUT` up instead of asking again, so no loop runs forever.

## 6. Who calls what

| Caller | Uses |
|---|---|
| Utility, the prompt loop | `readLine(UTIL_PROMPT, line, UTIL_LINE)`. `END_OF_INPUT` counts as `exit` |
| Utility, one-line commands (`add 250 Food lunch`, `del 7`) | `textToInt` and `textToAmount` on the words, then `cleanText` on the category and note before calling Tracker |
| Utility, `add` on its own | `readAmount`, then `readText` for the category (required, size 24), then `readText` for the note (optional, size 64), then `readDate` |
| Utility, `del` and `edit` | `readYesNo` for "Delete #12 Food 850.00? (y/n)" |
| Utility, `edit` | `readLine` for each field. An empty line keeps the old value; anything else is checked with `textToAmount` or `parseDate` |
| Tracker, main.c | Nothing. Only Utility talks to Input |

## 7. Watch-outs

| Problem | Rule |
|---|---|
| Prompt not shown | Call `fflush(stdout)` after every prompt |
| `scanf` or `getchar` anywhere else | Never use them. Input does all the keyboard reading |
| A comma in a category breaks `expenses.csv` | Every piece of text goes through `cleanText` before Tracker sees it |
| `if(readInt(...))` | `SUCCESS` is 0, so write `== SUCCESS`. `if(textToInt(...))` is fine, because it is a yes/no function |
| Ctrl+Z on Windows | It only works at the start of a line, followed by Enter |

## 8. Tests (in the scratchpad, input from a file)

Run `t_input.exe < in.txt`, so the "typing" is the same every time.

| Function | Input lines | Expect |
|---|---|---|
| `readInt(1, 9)` | `abc`, `0`, `7x`, ` 5 ` | 3 retry messages, then 5 |
| `readAmount` | `-5`, `0`, `12.345`, `abc`, `99999999`, `250.5` | 5 retries, then 250.50 |
| `readDate`, today 14-11-2026 | empty line | 14-11-2026 |
| `readDate` | `31-02-2026`, `15-11-2026`, `01-11-2026` | 2 retries, then 01-11-2026 |
| `readYesNo` | `maybe`, `Y` | 1 retry, then 1. `no` gives 0 |
| `readText`, required | empty line, `   `, ` Food ` | 2 retries, then `Food` |
| `readText`, optional | empty line | `""` |
| `readLine`, size 16 | a 40-character line, then `next` | The first 15 characters, then `next` |
| `cleanText` | `"  lunch, office "` | `"lunch; office"` |
| `textToInt` | `"7"`, `"7x"`, `""` | 1, 0, 0 |
| `textToAmount` | `"10.50"`, `"10.505"` | 1, 0 |
| Every read function, empty file | — | `END_OF_INPUT`, with no endless loop |
| Every read function, file with CRLF line endings | — | Same results |
| NULL `buf` or `out` | — | `PARAMETER_NOT_FOUND` |

## 9. Build order

1. Add `END_OF_INPUT` 112 to `Errors.h`.
2. Write `Input.h` from section 3.
3. Write `cleanText`, `textToInt` and `textToAmount`. They don't read the keyboard, so they are the easiest to test.
4. Write `eatRestOfLine` and `readLine`, then test them with a redirected file.
5. Write `readInt`, `readAmount`, `readYesNo` and `readText`.
6. Write `readDate`.
7. In the Utility plan, replace `readWholeInt` and `readWholeAmount` with `textToInt` and `textToAmount`.

Not covered: there is no way to cancel a prompt halfway, such as typing `q` to stop `add`. Only Ctrl+Z ends the input.

## 10. As written (14-11-2026)

`Input.h` is 55 lines and `Input.c` is 295, with 0 warnings. `END_OF_INPUT` 112 was added to `Errors.h`, marked `// CHANGED FABLE`. No other file was changed. The first test run passed, so no bug had to be fixed.

Small differences from the plan above:

| Plan | As written | Why |
|---|---|---|
| `textToAmount` uses the `%lf%n` whole-text check | It first walks the text by hand: spaces, digits, at most one dot, digits, spaces. Then `sscanf "%lf"` only turns it into a number | `sscanf` alone accepts `-5`, `+5`, `1e3`, `inf`, `nan` and `0x1A`. The walk also gives the count of decimals for free |
| `textToInt` uses `%d%n` | The same, plus a count of the digits first: more than 9 gives 0 | A number that does not fit in an `int` would come back wrong |
| `readDate` returns 3 codes | It also returns `INVALID_DATE` if `today` is not a real date | With a bad `today`, every typed date would count as "in the future" and the loop could only end with Enter |
| `readText` cuts at `size - 1` | It cuts, then runs `cleanText` again | The cut can land right after a space |
| `readLine` | It sets `buf` to an empty string before reading and again on `END_OF_INPUT` | A failed read never leaves old text in the buffer |

Test files (scratchpad, folder `inpt`): `t_input.c` with 80 checks, `gen.py` that writes the input files, and `t_link.c`. Run as `t.exe < in.txt`.

| Run | Result |
|---|---|
| `in.txt` (LF) | All 80 checks passed |
| `in_crlf.txt` (CRLF) | All passed, output identical to the LF run |
| `cat in.txt \| t.exe` (piped) | All passed, output identical |
| `empty.txt` | Every read returned `END_OF_INPUT` and the program ended by itself |
| Retry messages | 4 for whole numbers, 6 for amounts, 3 for dates, 2 for yes/no, 2 for empty text: exactly what the input file should cause |
| Every `src/*.c` linked together with `Input.c` | No duplicate names, 0 warnings |
