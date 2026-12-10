#include "CategoryList.h"
#include<stdlib.h>
#include<stdio.h>
#include<ctype.h>


int strEqualIgnoreCase(const char *a, const char *b){
    /*  ARTIFACT DEFINITION
        1 if the two strings match ignoring case, using tolower per character
    */

    if(a == NULL || b == NULL)
        return 0;

    int i = 0;
    while(a[i] != '\0' && b[i] != '\0'){
        if(tolower((unsigned char)a[i]) != tolower((unsigned char)b[i]))
            return 0;
        i++;
    }

    return a[i] == '\0' && b[i] == '\0';    // both must end together, so "Food" does not match "Foodie"
}


int catFind(CP *l, const char *name){
    /*  ARTIFACT DEFINITION
        Puts the matching node in result, or returns a not-found code
    */

    if(l == NULL)
        return PARAMETER_NOT_FOUND;

    l->result = NULL;                   // so a failed call never leaves an old node here

    if(name == NULL)
        return PARAMETER_NOT_FOUND;

    for(CL *temp = l->HEAD; temp != NULL; temp = temp->NEXT){
        if(strEqualIgnoreCase(temp->CategoryName, name)){
            l->result = temp;
            return SUCCESS;
        }
    }
    return CATEGORY_NOT_FOUND;
}


int catFindOrCreate(CP *l, const char *name){
    /*  ARTIFACT DEFINITION
        Finds it, or appends a new node with budget 0, then puts it in result
    */

    int status = catFind(l, name);
    if(status != CATEGORY_NOT_FOUND)    // found it, or l / name was NULL
        return status;

    CL *newnode = (CL*)malloc(sizeof(CL));
    if(newnode == NULL)
        return MEM_ALLOCATION_FAIL;

    newnode->CategoryID = l->count + 1;     // categories are never deleted, so this is also its menu number
    snprintf(newnode->CategoryName, sizeof newnode->CategoryName, "%s", name);
    newnode->MonthlyBudget = 0;
    newnode->MonthlyExpenditure = 0;
    newnode->alert80 = 0;
    newnode->alert100 = 0;
    newnode->NEXT = NULL;

    // added at the end, so the menu numbers of older categories never change
    if(l->HEAD == NULL){
        l->HEAD = newnode;
    }
    else{
        CL *temp = l->HEAD;
        while(temp->NEXT != NULL)
            temp = temp->NEXT;
        temp->NEXT = newnode;
    }

    l->count++;
    l->result = newnode;
    return SUCCESS;
}


int catSetBudget(CP *l, const char *name, double amount){
    /*  ARTIFACT DEFINITION
        Find or create, set the budget, clear both alert flags. Rejects a negative amount
    */

    if(amount < 0)                      // checked first, so a bad amount never creates a category
        return INVALID_AMOUNT;

    int status = catFindOrCreate(l, name);
    if(status != SUCCESS)
        return status;

    l->result->MonthlyBudget = amount;
    l->result->alert80 = 0;             // alerts get checked again against the new limit
    l->result->alert100 = 0;
    return SUCCESS;
}


int catGetByIndex(CP *l, int i){
    /*  ARTIFACT DEFINITION
        Puts node number i, counting from 1, in result, for the "pick a category" menu
    */

    if(l == NULL)
        return PARAMETER_NOT_FOUND;

    l->result = NULL;

    if(i < 1 || i > l->count)
        return CATEGORY_NOT_FOUND;

    CL *temp = l->HEAD;
    for(int step = 1; step < i; step++)
        temp = temp->NEXT;

    l->result = temp;
    return SUCCESS;
}


int catPrint(const CP *l){
    /*  ARTIFACT DEFINITION
        Numbered list of name, spent / budget and % used. Shows "no budget" when the budget is 0
    */

    if(l == NULL)
        return PARAMETER_NOT_FOUND;

    printf("CATEGORIES \n");

    for(CL *temp = l->HEAD; temp != NULL; temp = temp->NEXT){
        if(temp->MonthlyBudget > 0){
            printf("| %d | %s | SPENT - %.2f | BUDGET - %.2f | USED - %.0f%% | \n", temp->CategoryID, temp->CategoryName,
                   temp->MonthlyExpenditure, temp->MonthlyBudget, temp->MonthlyExpenditure / temp->MonthlyBudget * 100);
        }
        else{
            printf("| %d | %s | SPENT - %.2f | no budget | \n", temp->CategoryID, temp->CategoryName, temp->MonthlyExpenditure);
        }
    }

    printf(" **END OF CATEGORIES** \n");
    return SUCCESS;
}


int catResetMonth(CP *l){
    /*  ARTIFACT DEFINITION
        New month: spent and both flags back to 0, budgets kept
    */

    if(l == NULL)
        return PARAMETER_NOT_FOUND;

    for(CL *temp = l->HEAD; temp != NULL; temp = temp->NEXT){
        temp->MonthlyExpenditure = 0;
        temp->alert80 = 0;
        temp->alert100 = 0;
    }
    return SUCCESS;
}


int catFree(CP *l){
    /*  ARTIFACT DEFINITION
        Free every node, list back to empty
    */

    if(l == NULL)
        return PARAMETER_NOT_FOUND;

    CL *temp = l->HEAD;
    while(temp != NULL){
        CL *next = temp->NEXT;          // save it first, temp is gone after free
        free(temp);
        temp = next;
    }

    l->HEAD = NULL;
    l->count = 0;
    l->result = NULL;
    return SUCCESS;
}
