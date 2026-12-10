A CSV file is a plain text file: one expense per line, values separated by commas. You don't create it separately. Opening a file for writing in C creates it if it doesn't exist.

Saving (on exit and after every change):

Open data/expenses.tmp with fopen in "w" mode, which creates or empties it.
If fopen returns NULL, the data folder is probably missing. Print an error and stop.
Write the header line once: id,date,category,amount,note.
Walk the expense list from head to tail. For each node, fprintf one line: id, the date as text, category, amount, note, then a newline.
Close the file with fclose.
remove the old expenses.csv, then rename the .tmp file to expenses.csv. If the program crashes mid-write, the old file is still intact.
Loading (at start-up):

Open data/expenses.csv with fopen in "r" mode. If it returns NULL, this is the first run, so start with an empty list.
Read the header line with fgets and ignore it.
Loop fgets, one line at a time, until it returns NULL.
Split each line with sscanf into id, year, month, day, category, amount and note.
Skip and count any bad lines, then report the count.
For each good line, calloc a node, fill it, and pass it through the same insert, category and month functions the menu uses.
Track the largest id, then set nextId to that plus 1.
Close the file with fclose.
Two things to watch:

When the user types a note, replace any commas with ;. Otherwise a comma in a note breaks the columns.
budgets.csv works the same way, with two columns: category and budget.

Done 13-11-2026: replaced by storage.md, which describes the code as written. Differences from this plan:

The tmp file is path + ".tmp" (data/expenses.csv.tmp), so tests can use any path.
Storage never prints. A missing data folder returns FILE_ERROR and Tracker prints the message.
Nodes come from createNode, then the file's ID replaces the new one. No calloc in Storage.
Storage fills only the lists. Totals, months and alert flags come from rebuildTotals in Tracker.
The bad-line count comes back through int *bad, not the return value.
budgets.csv keeps every category, budget 0 too, in list order, so menu numbers stay the same.
The note is the last column, so a comma inside a note no longer breaks the row. A comma in a category still does.
