#ifndef UTILITY_H
#define UTILITY_H

#include"Tracker.h"     // brings every module and Errors.h
// Input.h, <stdio.h>, <string.h> and <stdlib.h> only in Utility.c

// Utility is the command prompt: the user types whole commands like a Linux terminal (add 250 Food lunch, help, man filter, error 108)
// it reads each line through Input, picks the command, checks the words after it, and calls one Tracker or list function
// it never changes a list itself, and it is the only module that prints error text

#define UTIL_PROMPT "expense> "     // the prompt text
#define UTIL_LINE 256               // the longest command line, the same as INPUT_LINE
#define UTIL_MAX_WORDS 3            // the most words any command cuts after its name: filter date <from> <to>


int utilityRun(Tracker *t);
// the prompt loop. Runs until the user types exit or the input ends (Ctrl+Z), then returns so main.c can call trackerFree
// SUCCESS, PARAMETER_NOT_FOUND if t is NULL

int printError(int code);
// prints one line: Error 108 FILE_ERROR: a file could not be opened or saved, check the data folder
// SUCCESS, INVALID_NUMBER if the code is not in Errors.h

int printErrorList(void);
// prints every code with its name and its sentence. SUCCESS

int printHelp(void);
// prints every command with a one-line summary. SUCCESS

int printManual(const char *command);
// prints one command's page: NAME, USAGE, DESCRIPTION, EXAMPLES, like a Linux man page
// SUCCESS, PARAMETER_NOT_FOUND if command is NULL, UNKNOWN_COMMAND if there is no such command

#endif
