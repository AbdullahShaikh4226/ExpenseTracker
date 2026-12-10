#include"Storage.h"
#include<stdio.h>
#include<string.h>


static int getRow(FILE* f, char* buf, int size, int* tooLong){

    // reads one line into buf without the "\r\n" at the end. 1 = got a line, 0 = end of file
    // *tooLong = 1 if the line did not fit in buf, the rest of it is thrown away so the next row starts clean

    *tooLong = 0;

    if(fgets(buf, size, f) == NULL)
        return 0;

    if(strchr(buf, '\n') == NULL && !feof(f)){     // no newline and the file is not over: the line is longer than buf
        *tooLong = 1;
        int c = fgetc(f);
        while(c != '\n' && c != EOF)                // throw away the rest of the long line
            c = fgetc(f);
    }

    buf[strcspn(buf, "\r\n")] = '\0';               // same as logPrintLast, also drops the \r of a file saved by Notepad
    return 1;
}


static int parseExpenseRow(char* line, int* id, Date* date, char* cat, double* amount, char* note){

    // splits "7,13-11-2026,Food,250.00,lunch" into its 5 columns. 1 = good row, 0 = bad row
    // cuts line at its first 4 commas, the same way logPrintLast cuts a log line, so commas inside the note stay
    // cat must hold 24 chars and note 64

    char* col[5];           // where each column starts inside line
    int used;               // how many characters sscanf read

    col[0] = line;
    for(int i = 1; i < 5; i++){
        col[i] = strchr(col[i - 1], ',');
        if(col[i] == NULL)                  // fewer than 4 commas
            return 0;
        *col[i] = '\0';                     // the column before ends here
        col[i]++;                           // this column starts after the comma
    }

    used = 0;
    if(sscanf(col[0], "%d%n", id, &used) != 1 || col[0][used] != '\0')     // "7" is fine, "7x" is not
        return 0;
    if(*id <= 0)
        return 0;

    if(!parseDate(col[1], date))            // 31-02-2026 and 13/11/2026 are rejected here
        return 0;

    if(strlen(col[2]) == 0 || strlen(col[2]) > 23)     // empty, or too long for EL category
        return 0;
    strcpy(cat, col[2]);

    used = 0;
    if(sscanf(col[3], "%lf%n", amount, &used) != 1 || col[3][used] != '\0')
        return 0;
    if(*amount <= 0)
        return 0;

    snprintf(note, 64, "%s", col[4]);       // the rest of the line, cut at 63 like createNode does
    return 1;
}


static int parseBudgetRow(char* line, char* name, double* budget){

    // splits "Food,5000.00" into name and budget. 1 = good row, 0 = bad row. name must hold 24 chars

    char* comma = strchr(line, ',');
    int used = 0;

    if(comma == NULL)
        return 0;
    *comma = '\0';                          // line now holds only the name
    comma++;                                // the budget starts here

    if(strlen(line) == 0 || strlen(line) > 23)
        return 0;
    strcpy(name, line);

    if(sscanf(comma, "%lf%n", budget, &used) != 1 || comma[used] != '\0')     // "50abc" and "5,x" are bad
        return 0;
    if(*budget < 0)                         // 0 is fine, it means no budget set
        return 0;

    return 1;
}


static int replaceFile(const char* tmp, const char* path){

    // puts the finished .tmp file in place of the old file
    // Windows rename fails if path already exists, so the old file is removed first

    remove(path);                           // fails on the very first save because there is no old file, that is fine
    if(rename(tmp, path) != 0)              // the .tmp is kept, so the data is not lost
        return FILE_ERROR;

    return SUCCESS;
}


int LoadExpenses(const char* path, EP* list, int *bad){

    // reads every row of the expense file into list, oldest at HEAD. Keeps the file's IDs
    // *bad = rows skipped because they were damaged. A missing file is a first run, not an error

    if(path == NULL || bad == NULL || list == NULL){
        return PARAMETER_NOT_FOUND;
    }
    *bad = 0;                               // CHANGED: the count starts at 0, set after the NULL check
    if(list->nextId < 1)                    // CHANGED: EP list = {0} gives 0, IDs start at 1 because load rejects ID 0
        list->nextId = 1;

    FILE* f = fopen(path, "r");
    if(f == NULL)
        return SUCCESS;

    int maxID = 0;
    int lineNo = 0;

    char line[STORE_LINE];
    int tooLong;
    int badLines = 0;
    int id;
    Date date;
    char cat[24];                           // same size as EL category
    double amount;
    char note[64];                          // same size as EL note
    int status;

    while(getRow(f, line, STORE_LINE, &tooLong)){

        lineNo++;

        if(tooLong){                        // damaged, longer than any real row
            badLines++;
            continue;
        }
        if(line[0] == '\0')                 // blank line, often the last one, not damaged
            continue;
        if(lineNo == 1 && strcmp(line, EXPENSE_HEADER) == 0)
            continue;
        if(!parseExpenseRow(line, &id, &date, cat, &amount, note)){
            badLines++;
            continue;
        }

        status = createNode(list, amount, cat, note, date);
        if(status != SUCCESS){              // out of memory: stop, Tracker frees what was loaded
            fclose(f);
            *bad = badLines;
            return status;
        }

        list->result->ID = id;              // createNode gave it nextId, the file's ID wins
        insertList(list, list->result);     // the file is sorted, so this adds at TAIL every time

        if(id > maxID)
            maxID = id;
    }

    fclose(f);
    *bad = badLines;

    if(list->nextId <= maxID)               // the next new expense gets a number no row uses
        list->nextId = maxID + 1;

    return SUCCESS;
}


int SaveExpenses(const char* path, const EP* list){

    // writes every expense, HEAD to TAIL, to path.tmp, then swaps it in for path
    // if anything fails the old file is untouched

    if(path == NULL || list == NULL)
        return PARAMETER_NOT_FOUND;

    char tmp[FILENAME_MAX];                 // FILENAME_MAX comes from stdio.h, the longest file name allowed
    snprintf(tmp, sizeof tmp, "%s.tmp", path);     // "data/expenses.csv" becomes "data/expenses.csv.tmp"

    FILE* f = fopen(tmp, "w");
    if(f == NULL)                           // usually the data folder is missing
        return FILE_ERROR;

    fprintf(f, "%s\n", EXPENSE_HEADER);

    char dateText[11];
    EL *temp;
    temp = list->HEAD;

    while(temp != NULL){
        dateToText(temp->date, dateText, sizeof dateText);
        fprintf(f, "%d,%s,%s,%.2f,%s\n", temp->ID, dateText, temp->category, temp->amount, temp->note);
        temp = temp->NEXT;
    }

    int failed = ferror(f);                 // 1 if a write failed, for example the disk is full
    if(fclose(f) != 0)
        failed = 1;
    if(failed){
        remove(tmp);
        return FILE_ERROR;
    }

    return replaceFile(tmp, path);
}


int LoadBudgets(const char* path, CP *cats, int *bad){

    // reads every "name,budget" row and sets that budget, creating the category in file order
    // *bad = rows skipped. A missing file is a first run, not an error

    if(path == NULL || cats == NULL || bad == NULL)
        return PARAMETER_NOT_FOUND;
    *bad = 0;

    FILE* f = fopen(path, "r");
    if(f == NULL)
        return SUCCESS;

    char line[STORE_LINE];
    int tooLong;
    int lineNo = 0;
    int badLines = 0;
    char name[24];                          // same size as CategoryName
    double budget;
    int status;

    while(getRow(f, line, STORE_LINE, &tooLong)){

        lineNo++;

        if(tooLong){
            badLines++;
            continue;
        }
        if(line[0] == '\0')
            continue;
        if(lineNo == 1 && strcmp(line, BUDGET_HEADER) == 0)
            continue;
        if(!parseBudgetRow(line, name, &budget)){
            badLines++;
            continue;
        }

        status = catSetBudget(cats, name, budget);     // finds or creates, a name twice means the last row wins
        if(status != SUCCESS){
            fclose(f);
            *bad = badLines;
            return status;
        }
    }

    fclose(f);
    *bad = badLines;
    return SUCCESS;
}


int SaveBudgets(const char* path, const CP *cats){

    // writes every category, budget 0 too, in list order, so the menu numbers come back the same

    if(path == NULL || cats == NULL)
        return PARAMETER_NOT_FOUND;

    char tmp[FILENAME_MAX];
    snprintf(tmp, sizeof tmp, "%s.tmp", path);

    FILE* f = fopen(tmp, "w");
    if(f == NULL)
        return FILE_ERROR;

    fprintf(f, "%s\n", BUDGET_HEADER);

    CL *temp;
    temp = cats->HEAD;

    while(temp != NULL){
        fprintf(f, "%s,%.2f\n", temp->CategoryName, temp->MonthlyBudget);
        temp = temp->NEXT;
    }

    int failed = ferror(f);
    if(fclose(f) != 0)
        failed = 1;
    if(failed){
        remove(tmp);
        return FILE_ERROR;
    }

    return replaceFile(tmp, path);
}
