#ifndef ERRORS_H
#define ERRORS_H

// status codes shared by every module, moved here from ExpenseList.h so CategoryList.h can use them too

#define  SUCCESS 0
#define  MEM_ALLOCATION_FAIL 100
#define  PARAMETER_NOT_FOUND 101    // a required pointer was NULL
#define  ID_NOT_FOUND 102           // no node has this ID
#define  CATEGORY_NOT_FOUND 103     // no category has this name or number
#define  INVALID_AMOUNT 104         // amount below 0
#define  MONTH_NOT_FOUND 105
#define  INVALID_DATE 106
#define  STACK_EMPTY 107
#define  FILE_ERROR 108
#define  INVALID_NUMBER 109
#define  NOT_ENOUGH_DATA 110        // CHANGED: Predictor has too few months, it is before day 5, or there are no expenses
#define  UNKNOWN_COMMAND 111
#define  END_OF_INPUT 112           // CHANGED FABLE: new, for Input. The input has ended (Ctrl+Z), nothing more to read. 111 is kept free for Utility's UNKNOWN_COMMAND

#endif
