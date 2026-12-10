#include "Date.h"
#include "Errors.h"
#include<stdio.h>
#include<time.h>

int dateKey(Date d){
    
    // format YYYY MM DD
    
    return d.y * 10000 + d.m * 100 + d.d;
}

Date getTodayDate(void){

    // using  time.h lib for getting accurate date
    // also taking timpestamp for future use
    
    time_t CurrentTime = time(NULL);
    struct tm *local = localtime(&CurrentTime);

    Date Today = {0, 0, 0};
    if(local == NULL) return Today;

    Today.d = local->tm_mday;
    Today.m = local->tm_mon + 1;
    Today.y = local->tm_year + 1900;

    return Today;
}

int isLeapYear(Date d){

    // returns 1 for leap year and 0 for not a leap year 

    int year = d.y;
    if ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0)) {
        return 1;
    } 
    else {
        return 0;
    }
}

int daysInMonth(Date d){

    // return the number of days for given month 
    // use leap year func for feb 28 or 29 days

    int days = 0;
    int month = d.m;

    if(month == 2){
        if(isLeapYear(d)){
            return days = 29; 
        }
        else return days = 28;
    }
    else if(month == 8 || month == 7){
        return days = 31;
    }
    else if((month < 8 && month % 2 != 0) || (month > 8 && month % 2 == 0)){
        days = 31;
    }
    else{
        days = 30;   
    }

    return days;

}

int validateDate(Date d){

    // this is for the validation of the date
    // check the entire date and see if it is valid or not
    // just for security do the system doesnt crash

    // returns 1 if the date really exists, 0 if not. Month must be 1–12, day 1 to daysInMonth, year 1900–2100. It only checks numbers, not text format.

    int MAX_days = daysInMonth(d);
    if(d.d <= 0 || d.d > MAX_days)              
        return 0;
    else if(d.m <= 0 || d.m > 12)               
        return 0;
    else if(d.y < 1900 || d.y > 2100)           
        return 0;
    else 
        return 1;
}

int parseDate(const char *text, Date *out){

    // turns text like "26-10-2026" (DD-MM-YYYY) into a Date
    // returns 1 if the text is a real date, 0 if not
    // out is only filled when the date is valid

    if(text == NULL || out == NULL)
        return 0;

    Date temp = {0, 0, 0};
    int used = 0;                       // how many characters sscanf read

    if(sscanf(text, "%d-%d-%d%n", &temp.d, &temp.m, &temp.y, &used) != 3)
        return 0;

    // only spaces or a newline may come after the date, so "26-10-2026xyz" is rejected
    for(int i = used; text[i] != '\0'; i++){
        if(text[i] != ' ' && text[i] != '\t' && text[i] != '\n' && text[i] != '\r')
            return 0;
    }

    if(!validateDate(temp))
        return 0;

    *out = temp;
    return 1;
}

static int dayNumber(Date d){       // CHANGED: new, days since 01-01-1900 (that date gives 0). Only daysBetween and weekday use it

    int total = 0;
    Date temp = {1, 1, 0};          // isLeapYear and daysInMonth take a Date, so build one for each year and month

    for(int year = 1900; year < d.y; year++){
        temp.y = year;
        total += isLeapYear(temp) ? 366 : 365;
    }

    temp.y = d.y;
    for(int month = 1; month < d.m; month++){
        temp.m = month;
        total += daysInMonth(temp);
    }

    return total + d.d - 1;
}

int daysBetween(Date a, Date b){

    return dayNumber(b) - dayNumber(a);
}

int weekday(Date d){

    return (dayNumber(d) + 1) % 7;  // 01-01-1900 was a Monday, so day 0 gives 1
}

int dateToText(Date d, char *out, int size){

    if(out == NULL || size < 11)    // "DD-MM-YYYY" is 10 characters plus '\0'
        return PARAMETER_NOT_FOUND;

    snprintf(out, size, "%02d-%02d-%04d", d.d, d.m, d.y);
    return SUCCESS;
}
