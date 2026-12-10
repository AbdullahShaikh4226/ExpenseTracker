#ifndef DATE_H
#define DATE_H

typedef struct Date
{
    int d, m, y;
} Date;

int dateKey(Date d);
// converts date into a single number easy for representation 

Date getTodayDate(void);
// take todays date as an input

int isLeapYear(Date d);
// check leap year 

int daysInMonth(Date d);
// check months valid days

/*
    How to make it:

        Keep an array of 12 day counts, January to December: 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31.
        Return the entry for month m. Arrays start at 0, so January is index 0.
        If m is 2 and the year is a leap year, return 29 instead.
        The leap year rule:

        Divisible by 4 is a leap year,
        except divisible by 100 is not,
        except divisible by 400 is again.
        So 2028 is a leap year, 2100 is not, and 2000 is.
*/

int validateDate(Date d);
// reject bad inputs only accept proper ones format- DD-MM-YYYY or YY not yet decided 

int parseDate(const char *text, Date *out);
// handles the text. It turns "2026-10-26" into three numbers and rejects text that isn't even in the right shape, like "abc".



int daysBetween(Date a, Date b);
// whole days from a to b, negative if b is before a. 05-10-2026 to 04-11-2026 gives 30. Used by recurring bills

int weekday(Date d);
// 0 = Sunday to 6 = Saturday. 13-11-2026 gives 5 (Friday). Used by the busiest-weekday prediction

int dateToText(Date d, char *out, int size);
// writes d into out as DD-MM-YYYY. SUCCESS, or PARAMETER_NOT_FOUND if out is NULL or size is below 11

#endif