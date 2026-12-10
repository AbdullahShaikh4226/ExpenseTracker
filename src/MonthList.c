#include "MonthList.h"
#include "CategoryList.h"
#include<stdio.h>
#include<stdlib.h>

int monthKey(int m, int y){
    return (y * 100 + m);
}


int monthFind(MP *l, int m, int y){
    if(l == NULL)
        return PARAMETER_NOT_FOUND;

    l->result = NULL;                   // CHANGED: so a failed search never leaves an old month here

    ML *temp;
    temp = l->HEAD;


    while(temp != NULL){
        if(temp->m == m && temp->y == y){
            l->result = temp;
            return SUCCESS;
        }
        temp = temp->NEXT;
    }

    return MONTH_NOT_FOUND;
}


int monthFindOrCreate(MP *l, int m, int y){

    if(l == NULL)
        return PARAMETER_NOT_FOUND;

    if((m < 1 || m > 12) || (y < 1900 || y > 2100))
        return INVALID_DATE;

    if(monthFind(l, m, y) == SUCCESS){
        return SUCCESS;                     // monthFind already set l->result
    }

    if(l->HEAD == NULL){
        ML* n = (ML*)malloc(sizeof(ML));    // CHANGED: n was never declared, make the node here
        if(n == NULL)
            return MEM_ALLOCATION_FAIL;
        n->m = m;                           // CHANGED: fill every field, cats must be NULL before monthAdd reads it
        n->y = y;
        n->MonthExpense = 0;
        n->cats = NULL;
        n->NEXT = NULL;

        l->HEAD = n;
        l->TAIL = n;
        l->count++;
        l->result = n;
        return SUCCESS;
    }

    // CHANGED: compare against TAIL, l->result is NULL here because monthFind failed,
    // and (l->result->m, l->result->y) was a comma expression that only kept y
    if(monthKey(m, y) > monthKey(l->TAIL->m, l->TAIL->y)){

        while(monthKey(l->TAIL->m, l->TAIL->y) < monthKey(m, y)){
            ML* newnode = (ML*)malloc(sizeof(ML));
            if(newnode == NULL)
                return MEM_ALLOCATION_FAIL;     // months added so far are still in a row, so the list stays valid

            newnode->m = l->TAIL->m + 1;
            newnode->y = l->TAIL->y;
            if(newnode->m > 12){
                newnode->m = 1;
                newnode->y++;
            }
            newnode->MonthExpense = 0;
            newnode->cats = NULL;
            newnode->NEXT = NULL;

            l->TAIL->NEXT = newnode;
            l->TAIL = newnode;
            l->count++;
        }
        l->result = l->TAIL;
        return SUCCESS;
    }

    if(monthKey(m, y) < monthKey(l->HEAD->m, l->HEAD->y)){

        while(monthKey(l->HEAD->m, l->HEAD->y) > monthKey(m, y)){
            ML* newnode = (ML*)malloc(sizeof(ML));
            if(newnode == NULL)
                return MEM_ALLOCATION_FAIL;

            newnode->m = l->HEAD->m - 1;        // the month before HEAD, the year goes back before January
            newnode->y = l->HEAD->y;
            if(newnode->m < 1){
                newnode->m = 12;
                newnode->y--;
            }
            newnode->MonthExpense = 0;
            newnode->cats = NULL;

            newnode->NEXT = l->HEAD;
            l->HEAD = newnode;
            l->count++;
        }
        l->result = l->HEAD;                    // the loop stops when the target is HEAD
        return SUCCESS;
    }

    return MONTH_NOT_FOUND;
}


int monthAdd(MP *l, Date date, const char *category, double amount){

    ML* temp;
    if(l == NULL || category == NULL)
        return PARAMETER_NOT_FOUND;

    if(amount < 0)  
        return INVALID_AMOUNT;

    int conditionTrue;
    conditionTrue = monthFindOrCreate(l, date.m, date.y);
    if(conditionTrue == SUCCESS){
        temp = l->result;               // temp stays on the month for the whole function

        MC* cat = temp->cats;
        while(cat != NULL){
            if(strEqualIgnoreCase(cat->CategoryName, category)){
                cat->CategoryExpense += amount;
                temp->MonthExpense += amount;

                return SUCCESS;
            }
            cat = cat->NEXT;
        }

        // else create a new category
        MC* newnode = (MC*)malloc(sizeof(MC));

        if(newnode == NULL)
            return MEM_ALLOCATION_FAIL;

        snprintf(newnode->CategoryName, sizeof newnode->CategoryName, "%s", category);
        newnode->CategoryExpense = amount;
        newnode->NEXT = temp->cats;
        temp->cats = newnode;
        temp->MonthExpense += amount;

    }
    return conditionTrue;

}


int monthSubtract(MP *l, Date date, const char *category, double amount){

    ML *temp;
    if(l == NULL || category == NULL)
        return PARAMETER_NOT_FOUND;
    if(amount < 0)
        return INVALID_AMOUNT;

    int status = monthFind(l, date.m, date.y);
    if(status != SUCCESS)
        return status;                      // CHANGED: a missing month is an error, never created here

    temp = l->result;                       // temp stays on the month for the whole function

    MC* cat = temp->cats;
    while(cat != NULL){

        if(strEqualIgnoreCase(cat->CategoryName, category)){
            cat->CategoryExpense -= amount;
            temp->MonthExpense -= amount;

            if(cat->CategoryExpense < 0)
                cat->CategoryExpense = 0;
            if(temp->MonthExpense < 0)
                temp->MonthExpense = 0;

            return SUCCESS;
        }

        cat = cat->NEXT;
    }

    return CATEGORY_NOT_FOUND;
}


int monthCategoryTotal(const ML *month, const char *category, double *out){

    if(month == NULL || category == NULL || out == NULL)
        return PARAMETER_NOT_FOUND;

    *out = 0;

    MC* temp;
    
    temp = month->cats;

    while(temp != NULL){
        // if(temp->CategoryName == category){
        if(strEqualIgnoreCase(temp->CategoryName, category)){
            
            *out = temp->CategoryExpense;
            return SUCCESS;
        }
        temp = temp->NEXT;

    }

    return SUCCESS;
}


int monthPrint(const MP *l){

    if(l == NULL)
        return PARAMETER_NOT_FOUND;

    if(l->HEAD == NULL){
        printf("-NO MONTHS ADDED YET-\n");
        return SUCCESS;
    }

    ML *temp;
    temp = l->HEAD;

    while(temp != NULL){
        printf("| MONTH - %02d-%d | MONTH EXPENSE - %.2f | \n", temp->m, temp->y, temp->MonthExpense);
    
        if(temp->cats == NULL)
            printf("| CATEGORY - None | CATEGORY EXPENSE - No Expense Listed | \n");

        else{
            MC* cat = temp->cats;
            while(cat != NULL){
                printf("| CATEGORY - %s | CATEGORY EXPENSE - %.2f | \n", cat->CategoryName, cat->CategoryExpense);
                cat = cat->NEXT;
            }
        }

        temp = temp->NEXT;
    }

    return SUCCESS;
}


int monthFree(MP *l){

    if(l == NULL)
        return PARAMETER_NOT_FOUND;

    ML* temp;
    temp = l->HEAD;

    MC* temp2;

    while(temp != NULL){

        temp2 = temp->cats;                 // CHANGED: set for every month, so each month's chain gets freed
        while(temp2 != NULL){
            MC* nextCat = temp2->NEXT;      // CHANGED: save it first, temp2 is gone after free
            free(temp2);
            temp2 = nextCat;
        }

        ML* nextMonth = temp->NEXT;
        free(temp);
        temp = nextMonth;
    }

    l->HEAD = NULL;                         // CHANGED: list back to empty, old pointers would point at freed memory
    l->TAIL = NULL;
    l->count = 0;
    l->result = NULL;

    return SUCCESS;
}