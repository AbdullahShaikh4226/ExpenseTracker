#include<stdio.h>
#include"Tracker.h"     // brings every module
#include"Utility.h"     // the command prompt and printError

// main only starts the program, hands it to the prompt, and closes it
// no keyboard reads (Input), no commands (Utility), no list changes (Tracker), no globals, no exit()
// run it from the project folder, the data paths are relative: data/expenses.csv

int main(void){

    Tracker t;          // every list, the undo stack and today's date, passed as &t
    int bad = 0;        // damaged lines skipped in the two CSV files
    int status;

    // 1. load budgets.csv and expenses.csv, then work out every total
    status = trackerInit(&t, &bad);
    if(status != SUCCESS){
        printError(status);
        printf("The tracker could not start\n");
        return 1;                       // trackerInit already freed what it loaded, so no trackerFree here
    }

    // 2. tell the user if some lines could not be read
    if(bad > 0)
        printf("Skipped %d damaged lines in the data files\n", bad);

    // 3. the prompt runs until exit or Ctrl+Z
    utilityRun(&t);

    // 4. save both files, then free every structure
    status = trackerFree(&t);
    if(status != SUCCESS){
        printError(status);
        printf("The last changes may not be saved\n");
        return 0;                       // the program still ran and closed normally
    }

    // 5. done
    printf("Saved. Bye\n");
    return 0;
}
