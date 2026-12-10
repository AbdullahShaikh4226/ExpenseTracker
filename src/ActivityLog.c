#include"ActivityLog.h"
#include<stdio.h>
#include<string.h>



int logPush(const char* action, const char* text){

    time_t nowTimeStamp;
    struct tm* t;
    char stamp[17]; //with '\0'
    FILE* f;

    if(action == NULL || text == NULL)
        return PARAMETER_NOT_FOUND;

    nowTimeStamp = time(NULL);
    t = localtime(&nowTimeStamp);

    if(!t)
        strcpy(stamp, "00-00-0000 00:00");
    else
        strftime(stamp, sizeof stamp, "%d-%m-%Y %H:%M", t);

    f = fopen(LOG_FILE, "a");
    if(f == NULL)
        return FILE_ERROR;

    fprintf(f, "%s,%.6s,%.95s\n", stamp, action, text);    // CHANGED: one line, action and text cut so the line fits LOG_LINE
    fclose(f);

    return SUCCESS;
}


int logPrintLast(int k){

    char rows[LOG_SHOW_MAX][LOG_LINE];
    int total = 0;                          // CHANGED: lines read so far
    int start, n, i;
    FILE* f;

    if(k < 0)
        return INVALID_NUMBER;
    if(k == 0)                              // CHANGED: nothing to print, also stops % 0 below
        return SUCCESS;
    if(k > LOG_SHOW_MAX)                    // CHANGED: the ring only has LOG_SHOW_MAX rows
        k = LOG_SHOW_MAX;

    f = fopen(LOG_FILE, "r");
    if(f == NULL){
        printf("-NO ACTIVITY YET-\n");
        return SUCCESS;
    }

    while(fgets(rows[total % k], LOG_LINE, f) != NULL)
        total++;
    fclose(f);

    if(total == 0){
        printf("-NO ACTIVITY YET-\n");
        return SUCCESS;
    }

    if(total < k){
        start = 0;
        n = total;
    }
    else{
        start = total % k;
        n = k;
    }

    for(i = 0; i < n; i++){
        char* row = rows[(start + i) % k];
        char* action;
        char* text;

        row[strcspn(row, "\r\n")] = '\0';

        action = strchr(row, ',');
        if(action == NULL){
            printf("| %s | \n", row);
            continue;
        }
        *action = '\0';                     // CHANGED: row now holds only the time
        action++;

        text = strchr(action, ',');
        if(text == NULL){
            printf("| TIME - %s | ACTION - %s | \n", row, action);
            continue;
        }
        *text = '\0';                       // CHANGED: action now holds only the action, commas in text stay
        text++;

        printf("| TIME - %s | ACTION - %s | TEXT - %s | \n", row, action, text);
    }

    return SUCCESS;
}
