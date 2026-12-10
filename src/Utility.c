#include"Utility.h"
#include"Input.h"
#include<stdio.h>
#include<stdlib.h>      // system, for clear
#include<string.h>


// ---------------- the two tables ----------------

typedef struct ErrorInfo
{
    int code;
    const char *name;
    const char *text;

} ErrorInfo;

static const ErrorInfo ERRORS[] = {
    {SUCCESS,             "SUCCESS",             "it worked"},
    {MEM_ALLOCATION_FAIL, "MEM_ALLOCATION_FAIL", "out of memory, the action was not done"},
    {PARAMETER_NOT_FOUND, "PARAMETER_NOT_FOUND", "a required value was missing, this is a bug in the program"},
    {ID_NOT_FOUND,        "ID_NOT_FOUND",        "no expense has this ID, type list to see the IDs"},
    {CATEGORY_NOT_FOUND,  "CATEGORY_NOT_FOUND",  "no category has this name, type cats to see them"},
    {INVALID_AMOUNT,      "INVALID_AMOUNT",      "the amount must be above 0"},
    {MONTH_NOT_FOUND,     "MONTH_NOT_FOUND",     "there are no expenses in that month"},
    {INVALID_DATE,        "INVALID_DATE",        "not a real date, write it as DD-MM-YYYY"},
    {STACK_EMPTY,         "STACK_EMPTY",         "nothing to undo"},
    {FILE_ERROR,          "FILE_ERROR",          "a file could not be opened or saved, check the data folder"},
    {INVALID_NUMBER,      "INVALID_NUMBER",      "the number is out of range"},
    {NOT_ENOUGH_DATA,     "NOT_ENOUGH_DATA",     "not enough data yet for this prediction"},
    {UNKNOWN_COMMAND,     "UNKNOWN_COMMAND",     "unknown command, type help"},
    {END_OF_INPUT,        "END_OF_INPUT",        "the input ended"}
};
#define ERROR_ROWS (int)(sizeof(ERRORS) / sizeof(ERRORS[0]))     // size of the whole array / size of one row


typedef struct CommandInfo
{
    const char *name;
    const char *usage;
    const char *summary;
    const char *manual;         // DESCRIPTION and EXAMPLES; NAME and USAGE come from the fields above

} CommandInfo;

static const CommandInfo COMMANDS[] = {
    {"add", "add <amount> <category> [note]\n    add",
     "add an expense",
     "DESCRIPTION\n"
     "    With words: the amount, one-word category and the rest of the line as the note. The date is today\n"
     "    Alone: asks for the amount, category, note and date one at a time. Use this for a category\n"
     "    of more than one word or for another date\n"
     "    Amounts are above 0 with at most 2 decimals. Commas become ;\n"
     "EXAMPLES\n"
     "    add 250 Food lunch with team\n"
     "    add 1200 Rent\n"
     "    add\n"},
    {"del", "del <id>",
     "delete an expense",
     "DESCRIPTION\n"
     "    Shows the expense and asks before deleting it. undo brings it back\n"
     "EXAMPLES\n"
     "    del 14\n"},
    {"edit", "edit <id>",
     "change an expense",
     "DESCRIPTION\n"
     "    Asks for each value with the old one in [ ]. Enter keeps it. For the note, - clears it\n"
     "    A new date moves the expense to its place in date order. The ID stays the same\n"
     "EXAMPLES\n"
     "    edit 14\n"},
    {"list", "list\n    list -r",
     "show every expense, -r newest first",
     "DESCRIPTION\n"
     "    One row per expense, oldest first. -r walks the list backwards from the newest\n"
     "EXAMPLES\n"
     "    list\n"
     "    list -r\n"},
    {"filter", "filter cat <name>\n    filter date <from> <to>\n    filter amt <min> <max>",
     "show some expenses",
     "DESCRIPTION\n"
     "    cat   every expense of one category\n"
     "    date  every expense from one date to another, both included, DD-MM-YYYY\n"
     "    amt   every expense from one amount to another, min may be 0\n"
     "EXAMPLES\n"
     "    filter cat Food\n"
     "    filter date 01-11-2026 14-11-2026\n"
     "    filter amt 100 500\n"},
    {"search", "search <text>",
     "find expenses by their note",
     "DESCRIPTION\n"
     "    Every expense whose note contains the text. The text may have spaces\n"
     "EXAMPLES\n"
     "    search lunch\n"},
    {"undo", "undo",
     "take back the last add, delete or edit",
     "DESCRIPTION\n"
     "    Undoes the newest change first. Budgets are not undone. Undo starts empty after a restart\n"
     "EXAMPLES\n"
     "    undo\n"},
    {"budget", "budget <category> <amount>",
     "set a monthly budget, 0 removes it",
     "DESCRIPTION\n"
     "    Sets the monthly budget of a category, making the category if it is new\n"
     "    A warning shows at 80% of the budget and an alert at 100%, once each\n"
     "EXAMPLES\n"
     "    budget Food 5000\n"
     "    budget Food 0\n"},
    {"cats", "cats",
     "show the categories and budgets",
     "DESCRIPTION\n"
     "    Every category with this month's spending, its budget and the percent used\n"
     "EXAMPLES\n"
     "    cats\n"},
    {"months", "months",
     "show the total of every month",
     "DESCRIPTION\n"
     "    One line per month with its total, and its categories under it\n"
     "EXAMPLES\n"
     "    months\n"},
    {"dash", "dash",
     "show the dashboard",
     "DESCRIPTION\n"
     "    This month's spending, the month-end projection, next month's forecast,\n"
     "    one bar per category and the last actions\n"
     "EXAMPLES\n"
     "    dash\n"},
    {"predict", "predict",
     "show the predictions",
     "DESCRIPTION\n"
     "    Month-end projection, budget run-out days, next month's forecast, category trends,\n"
     "    the busiest weekday and recurring bills\n"
     "EXAMPLES\n"
     "    predict\n"},
    {"log", "log [count]",
     "show the last actions, 10 at most",
     "DESCRIPTION\n"
     "    The newest lines of the activity log, oldest of them first. Without a count it shows 10\n"
     "EXAMPLES\n"
     "    log\n"
     "    log 3\n"},
    {"links", "links",
     "show the linked list forward and backward",
     "DESCRIPTION\n"
     "    Prints the amounts from HEAD to NULL, then from TAIL to NULL, to show the doubly linked list\n"
     "EXAMPLES\n"
     "    links\n"},
    {"error", "error [code]",
     "explain an error code, or list them all",
     "DESCRIPTION\n"
     "    With a code: its name and what it means. Without: every code\n"
     "EXAMPLES\n"
     "    error\n"
     "    error 108\n"},
    {"help", "help",
     "show this list",
     "DESCRIPTION\n"
     "    Every command with one line about it. man <command> explains one in detail\n"
     "EXAMPLES\n"
     "    help\n"},
    {"man", "man <command>",
     "explain one command",
     "DESCRIPTION\n"
     "    Shows the usage, description and examples of one command\n"
     "EXAMPLES\n"
     "    man filter\n"},
    {"clear", "clear",
     "clear the screen",
     "DESCRIPTION\n"
     "    Clears the terminal window\n"
     "EXAMPLES\n"
     "    clear\n"},
    {"exit", "exit",
     "save and leave",
     "DESCRIPTION\n"
     "    Saves both data files and closes the program. Ctrl+Z then Enter does the same\n"
     "EXAMPLES\n"
     "    exit\n"}
};
#define COMMAND_ROWS (int)(sizeof(COMMANDS) / sizeof(COMMANDS[0]))


// ---------------- public print functions ----------------

int printError(int code){

    for(int i = 0; i < ERROR_ROWS; i++){
        if(ERRORS[i].code == code){
            printf("Error %d %s: %s\n", ERRORS[i].code, ERRORS[i].name, ERRORS[i].text);
            return SUCCESS;
        }
    }
    return INVALID_NUMBER;
}


int printErrorList(void){

    printf("ERROR CODES\n");
    for(int i = 0; i < ERROR_ROWS; i++)
        printf("| CODE - %3d | NAME - %-19s | %s | \n", ERRORS[i].code, ERRORS[i].name, ERRORS[i].text);
    return SUCCESS;
}


int printHelp(void){

    printf("COMMANDS (type man <command> for details)\n");
    for(int i = 0; i < COMMAND_ROWS; i++)
        printf("  %-8s %s\n", COMMANDS[i].name, COMMANDS[i].summary);
    return SUCCESS;
}


static int findCommand(const char *name){

    // the row number in the command table, or -1
    for(int i = 0; i < COMMAND_ROWS; i++){
        if(strEqualIgnoreCase(COMMANDS[i].name, name))
            return i;
    }
    return -1;
}


int printManual(const char *command){

    if(command == NULL)
        return PARAMETER_NOT_FOUND;

    int i = findCommand(command);
    if(i < 0)
        return UNKNOWN_COMMAND;

    printf("NAME\n    %s - %s\n", COMMANDS[i].name, COMMANDS[i].summary);
    printf("USAGE\n    %s\n", COMMANDS[i].usage);
    printf("%s", COMMANDS[i].manual);
    return SUCCESS;
}


// ---------------- static helpers ----------------

static int splitWords(char *line, char *words[], int max, char **rest){

    // cuts the first max words out of line by writing '\0' after each, the same idea as cutting a CSV row in Storage
    // several spaces count as one. *rest = everything that was not cut, or an empty string. Returns the number of words

    char *p = line;
    int count = 0;

    while(count < max){

        while(*p == ' ' || *p == '\t')
            p++;
        if(*p == '\0')
            break;

        words[count] = p;
        count++;

        while(*p != '\0' && *p != ' ' && *p != '\t')
            p++;
        if(*p != '\0'){                 // a space: the word ends here
            *p = '\0';
            p++;
        }
    }

    while(*p == ' ' || *p == '\t')
        p++;
    *rest = p;

    return count;
}


static void printUsage(const char *name){

    int i = findCommand(name);
    if(i >= 0)
        printf("usage: %s\n", COMMANDS[i].usage);
}


static void showExpense(const EL *node){

    char dateText[11];
    dateToText(node->date, dateText, sizeof dateText);
    printf("| ID - %d | DATE - %s | CATEGORY - %s | AMOUNT - %.2f | NOTE - %s | \n",
           node->ID, dateText, node->category, node->amount, node->note);
}


static void report(int status){

    // prints a status code as words. SUCCESS prints nothing
    if(status == SUCCESS)
        return;

    printError(status);
    if(status == FILE_ERROR)
        printf("The change is kept in memory but was not saved\n");
}


static int wordToAmount(const char *word, double *out){

    // 1 if word is "0" or a valid amount. Budgets and filter minimums may be 0, textToAmount alone says no to 0
    if(strcmp(word, "0") == 0){
        *out = 0;
        return 1;
    }
    return textToAmount(word, out);
}


static int copyCategory(const char *word, char *cat){

    // copies one category word into cat (24 chars) and cleans it. 1 = fine, 0 = too long
    if(strlen(word) > 23){
        printf("Category too long, 23 characters at most\n");
        return 0;
    }
    snprintf(cat, 24, "%s", word);
    cleanText(cat);
    return 1;
}


// ---------------- one function per command with words ----------------
// wrong words: printUsage and return SUCCESS, nothing went wrong in the program
// END_OF_INPUT from a prompt goes back up, runCommand treats it like exit

static int cmdAdd(Tracker *t, char *rest){

    double amount;
    char cat[24];
    char note[64];
    Date date;
    int status;

    if(rest[0] == '\0'){                // prompt mode

        status = readAmount("Amount: ", &amount);
        if(status != SUCCESS)
            return status;
        status = readText("Category: ", cat, sizeof cat, 1);
        if(status != SUCCESS)
            return status;
        status = readText("Note (Enter for none): ", note, sizeof note, 0);
        if(status != SUCCESS)
            return status;
        status = readDate("Date DD-MM-YYYY (Enter for today): ", t->today, &date);
        if(status != SUCCESS)
            return status;
    }
    else{                               // add <amount> <category> [note]

        char *words[UTIL_MAX_WORDS];
        char *noteText;

        int n = splitWords(rest, words, 2, &noteText);
        if(n < 2 || !textToAmount(words[0], &amount)){
            printUsage("add");
            return SUCCESS;
        }
        if(!copyCategory(words[1], cat))
            return SUCCESS;

        snprintf(note, sizeof note, "%s", noteText);       // cut at 63 like the list
        cleanText(note);
        date = t->today;
    }

    status = addExpense(t, amount, cat, note, date);
    if(status == SUCCESS || status == FILE_ERROR){
        printf("Added ");
        showExpense(t->expenses.result);
    }
    return status;
}


static int readOneId(const char *name, char *rest, int *id){

    // the one word after del or edit must be a whole number and nothing may follow it. 1 = fine
    char *words[UTIL_MAX_WORDS];
    char *extra;

    int n = splitWords(rest, words, 1, &extra);
    if(n != 1 || extra[0] != '\0' || !textToInt(words[0], id)){
        printUsage(name);
        return 0;
    }
    return 1;
}


static int cmdDelete(Tracker *t, char *rest){

    int id;
    int yes;

    if(!readOneId("del", rest, &id))
        return SUCCESS;

    int status = findById(&t->expenses, id);
    if(status != SUCCESS)
        return status;

    showExpense(t->expenses.result);
    status = readYesNo("Delete this expense? (y/n) ", &yes);
    if(status != SUCCESS)
        return status;

    if(!yes){
        printf("Nothing deleted\n");
        return SUCCESS;
    }

    status = deleteExpense(t, id);
    if(status == SUCCESS || status == FILE_ERROR)
        printf("Deleted #%d. Type undo to bring it back\n", id);
    return status;
}


static int cmdEdit(Tracker *t, char *rest){

    int id;
    int yes;

    if(!readOneId("edit", rest, &id))
        return SUCCESS;

    int status = findById(&t->expenses, id);
    if(status != SUCCESS)
        return status;

    EL *node = t->expenses.result;
    showExpense(node);

    // the starting values: Enter keeps each one
    double amount = node->amount;
    char cat[24];
    char note[64];
    Date date = node->date;
    snprintf(cat, sizeof cat, "%s", node->category);
    snprintf(note, sizeof note, "%s", node->note);

    char prompt[128];
    char line[UTIL_LINE];
    char dateText[11];

    // amount
    snprintf(prompt, sizeof prompt, "Amount [%.2f]: ", amount);
    while(1){
        status = readLine(prompt, line, sizeof line);
        if(status != SUCCESS)
            return status;
        cleanText(line);
        if(line[0] == '\0' || textToAmount(line, &amount))
            break;
        printf("Enter an amount above 0, at most 2 decimals\n");
    }

    // category
    snprintf(prompt, sizeof prompt, "Category [%s]: ", cat);
    while(1){
        status = readLine(prompt, line, sizeof line);
        if(status != SUCCESS)
            return status;
        cleanText(line);
        if(line[0] == '\0')
            break;
        if(strlen(line) <= 23){
            snprintf(cat, sizeof cat, "%s", line);
            break;
        }
        printf("Category too long, 23 characters at most\n");
    }

    // note: Enter keeps it, - clears it
    snprintf(prompt, sizeof prompt, "Note [%s] (- clears): ", note);
    status = readLine(prompt, line, sizeof line);
    if(status != SUCCESS)
        return status;
    cleanText(line);
    if(strcmp(line, "-") == 0)
        note[0] = '\0';
    else if(line[0] != '\0'){
        snprintf(note, sizeof note, "%s", line);
        cleanText(note);
    }

    // date
    dateToText(date, dateText, sizeof dateText);
    snprintf(prompt, sizeof prompt, "Date [%s]: ", dateText);
    while(1){
        Date typed;
        status = readLine(prompt, line, sizeof line);
        if(status != SUCCESS)
            return status;
        cleanText(line);
        if(line[0] == '\0')
            break;
        if(parseDate(line, &typed) && dateKey(typed) <= dateKey(t->today)){
            date = typed;
            break;
        }
        printf("Enter a date as DD-MM-YYYY, not in the future\n");
    }

    // every value kept: no edit, no undo step, no log line
    if(amount == node->amount && strEqualIgnoreCase(cat, node->category) && strcmp(note, node->note) == 0
       && dateKey(date) == dateKey(node->date)){
        printf("Nothing changed\n");
        return SUCCESS;
    }

    status = readYesNo("Save the changes? (y/n) ", &yes);
    if(status != SUCCESS)
        return status;
    if(!yes){
        printf("Nothing changed\n");
        return SUCCESS;
    }

    status = editExpense(t, id, amount, cat, note, date);
    if(status == SUCCESS || status == FILE_ERROR){
        printf("Changed ");
        showExpense(t->expenses.result);
    }
    return status;
}


static int cmdList(Tracker *t, char *rest){

    int backward;

    if(rest[0] == '\0')
        backward = 0;
    else if(strcmp(rest, "-r") == 0)
        backward = 1;
    else{
        printUsage("list");
        return SUCCESS;
    }

    if(t->expenses.HEAD == NULL){
        printf("-NO EXPENSES YET-\n");
        return SUCCESS;
    }

    // only reads the list, never changes a pointer
    EL *temp;
    if(backward)
        temp = t->expenses.TAIL;
    else
        temp = t->expenses.HEAD;

    while(temp != NULL){
        showExpense(temp);
        if(backward)
            temp = temp->PREV;
        else
            temp = temp->NEXT;
    }

    printf("%d expenses\n", t->expenses.count);
    return SUCCESS;
}


static int cmdFilter(Tracker *t, char *rest){

    char *words[UTIL_MAX_WORDS];
    char *extra;

    int n = splitWords(rest, words, 3, &extra);
    if(n == 0 || extra[0] != '\0'){
        printUsage("filter");
        return SUCCESS;
    }

    if(strEqualIgnoreCase(words[0], "cat") && n == 2){
        // filterCategory compares with strcmp, so pass the stored spelling: "food" finds Food
        if(catFind(&t->categories, words[1]) == SUCCESS)
            return filterCategory(&t->expenses, t->categories.result->CategoryName);
        return filterCategory(&t->expenses, words[1]);
    }

    if(strEqualIgnoreCase(words[0], "date") && n == 3){
        Date from;
        Date to;
        if(!parseDate(words[1], &from) || !parseDate(words[2], &to)){
            printUsage("filter");
            return SUCCESS;
        }
        if(dateKey(from) > dateKey(to)){       // typed the wrong way round: swap
            Date swap = from;
            from = to;
            to = swap;
        }
        return filterRange(&t->expenses, from, to);
    }

    if(strEqualIgnoreCase(words[0], "amt") && n == 3){
        double min;
        double max;
        if(!wordToAmount(words[1], &min) || !wordToAmount(words[2], &max)){
            printUsage("filter");
            return SUCCESS;
        }
        if(min > max){
            double swap = min;
            min = max;
            max = swap;
        }
        return filterAmount(&t->expenses, min, max);
    }

    printUsage("filter");
    return SUCCESS;
}


static int cmdSearch(Tracker *t, char *rest){

    if(rest[0] == '\0'){
        printUsage("search");
        return SUCCESS;
    }
    return searchNote(&t->expenses, rest);     // the whole rest, so "search lunch with" works
}


static int cmdBudget(Tracker *t, char *rest){

    char *words[UTIL_MAX_WORDS];
    char *extra;
    char cat[24];
    double amount;

    int n = splitWords(rest, words, 2, &extra);
    if(n != 2 || extra[0] != '\0' || !wordToAmount(words[1], &amount)){
        printUsage("budget");
        return SUCCESS;
    }
    if(!copyCategory(words[0], cat))
        return SUCCESS;

    int status = setBudget(t, cat, amount);
    if(status == SUCCESS || status == FILE_ERROR){
        if(catFind(&t->categories, cat) == SUCCESS)     // the stored spelling: "food" shows as Food
            snprintf(cat, sizeof cat, "%s", t->categories.result->CategoryName);
        if(amount > 0)
            printf("Budget for %s set to %.2f\n", cat, amount);
        else
            printf("Budget for %s removed\n", cat);
    }
    return status;
}


static int cmdLog(char *rest){

    char *words[UTIL_MAX_WORDS];
    char *extra;
    int k = 10;

    int n = splitWords(rest, words, 1, &extra);
    if(n == 1 && (extra[0] != '\0' || !textToInt(words[0], &k))){
        printUsage("log");
        return SUCCESS;
    }
    return logPrintLast(k);             // k below 0 gives INVALID_NUMBER, which report prints
}


static int cmdError(char *rest){

    char *words[UTIL_MAX_WORDS];
    char *extra;
    int code;

    int n = splitWords(rest, words, 1, &extra);
    if(n == 0)
        return printErrorList();

    if(extra[0] != '\0' || !textToInt(words[0], &code)){
        printUsage("error");
        return SUCCESS;
    }
    if(printError(code) != SUCCESS)
        printf("No error code %d\n", code);
    return SUCCESS;
}


static int cmdMan(char *rest){

    char *words[UTIL_MAX_WORDS];
    char *extra;

    int n = splitWords(rest, words, 1, &extra);
    if(n != 1 || extra[0] != '\0'){
        printUsage("man");
        return SUCCESS;
    }
    if(printManual(words[0]) == UNKNOWN_COMMAND)
        printf("No manual entry for %s\n", words[0]);
    return SUCCESS;
}


static int noWords(const char *name, const char *rest){

    // 1 if nothing follows a command that takes no words, otherwise prints the usage
    if(rest[0] == '\0')
        return 1;
    printUsage(name);
    return 0;
}


// ---------------- the loop ----------------

static int runCommand(Tracker *t, const char *command, char *rest){

    // picks the command. Returns 1 to leave the loop, 0 to go on

    int status = SUCCESS;

    if(strEqualIgnoreCase(command, "add"))
        status = cmdAdd(t, rest);
    else if(strEqualIgnoreCase(command, "del"))
        status = cmdDelete(t, rest);
    else if(strEqualIgnoreCase(command, "edit"))
        status = cmdEdit(t, rest);
    else if(strEqualIgnoreCase(command, "list"))
        status = cmdList(t, rest);
    else if(strEqualIgnoreCase(command, "filter"))
        status = cmdFilter(t, rest);
    else if(strEqualIgnoreCase(command, "search"))
        status = cmdSearch(t, rest);
    else if(strEqualIgnoreCase(command, "undo")){
        if(noWords("undo", rest)){
            status = undoLast(t);
            if(status == STACK_EMPTY){
                printf("Nothing to undo\n");
                status = SUCCESS;
            }
            else if(status == SUCCESS || status == FILE_ERROR)
                printf("Undone\n");
        }
    }
    else if(strEqualIgnoreCase(command, "budget"))
        status = cmdBudget(t, rest);
    else if(strEqualIgnoreCase(command, "cats")){
        if(noWords("cats", rest))
            status = catPrint(&t->categories);
    }
    else if(strEqualIgnoreCase(command, "months")){
        if(noWords("months", rest))
            status = monthPrint(&t->months);
    }
    else if(strEqualIgnoreCase(command, "dash")){
        if(noWords("dash", rest))
            status = drawDashboard(t);
    }
    else if(strEqualIgnoreCase(command, "predict")){
        if(noWords("predict", rest))
            status = printPredictions(&t->expenses, &t->categories, &t->months, t->today);
    }
    else if(strEqualIgnoreCase(command, "log"))
        status = cmdLog(rest);
    else if(strEqualIgnoreCase(command, "links")){
        if(noWords("links", rest)){
            printForward(&t->expenses);
            status = printBackward(&t->expenses);
        }
    }
    else if(strEqualIgnoreCase(command, "error"))
        status = cmdError(rest);
    else if(strEqualIgnoreCase(command, "help")){
        if(noWords("help", rest))
            status = printHelp();
    }
    else if(strEqualIgnoreCase(command, "man"))
        status = cmdMan(rest);
    else if(strEqualIgnoreCase(command, "clear")){
        if(noWords("clear", rest))
            system("cls");              // the Windows command; on Linux it is "clear"
    }
    else if(strEqualIgnoreCase(command, "exit"))
        return 1;
    else{
        printf("Unknown command '%s'. Type help\n", command);
        return 0;
    }

    if(status == END_OF_INPUT)          // Ctrl+Z inside a prompt: leave like exit
        return 1;

    report(status);
    return 0;
}


int utilityRun(Tracker *t){

    if(t == NULL)
        return PARAMETER_NOT_FOUND;

    char line[UTIL_LINE];
    char *words[UTIL_MAX_WORDS];
    char *rest;

    printf("Expense Tracker. Type help to see the commands\n");

    while(1){

        report(checkMonthRollover(t));  // keeps t->today right if the program runs past midnight

        if(readLine(UTIL_PROMPT, line, sizeof line) != SUCCESS){
            printf("\n");               // Ctrl+Z or the end of a file: leave, main.c saves
            break;
        }

        if(splitWords(line, words, 1, &rest) == 0)
            continue;                   // empty line: the prompt again

        if(runCommand(t, words[0], rest))
            break;
    }

    return SUCCESS;
}
