#ifndef ACTIVITYLOG_H
#define ACTIVITYLOG_H

#include<time.h>
#include"Errors.h"

#define LOG_FILE "data/activity.csv"   // CHANGED: the permanent log, one line per action, never cleared
#define LOG_TEXT 96                    // longest message: 95 characters plus '\0'
#define LOG_LINE 128                   // CHANGED: one whole file line: time (16), action (up to 6), text (95), 2 commas, '\n', '\0'
#define LOG_SHOW_MAX 10

// file line: DD-MM-YYYY HH:MM,ACTION,text
// text is the last column, so a comma inside the text does not break the line

int logPush(const char* action, const char* text);
// appends one line to LOG_FILE, stamped with the current date and time, text cut at 95 characters
// action: ADD, DELETE, EDIT, UNDO, BUDGET or ALERT
// returns SUCCESS, PARAMETER_NOT_FOUND if action or text is NULL, FILE_ERROR if the file can't be opened

int logPrintLast(int k);
// prints the newest k lines, oldest of them first; k above LOG_SHOW_MAX becomes LOG_SHOW_MAX
// returns SUCCESS (prints -NO ACTIVITY YET- if the file is missing or empty, that is a first run, not an error)

#endif
