At the top: include "Date.h", <stdio.h> (for sscanf) and <time.h> (for today's date).

dateKey: turns a date into one number, year × 10000 + month × 100 + day. Bigger number means later date, so you can compare and sort dates with plain < and >.
getTodayDate: reads the computer's clock with time and localtime and returns today as a Date. It takes no input. The tm struct counts years from 1900 and months from 0, so add 1900 and 1.
isLeapYear: returns 1 if the year is a leap year, 0 if not, using the rule in your comment.
daysInMonth: returns how many days the month has (28–31), using the array plus isLeapYear for February.
validateDate: returns 1 if the date really exists, 0 if not. Month must be 1–12, day 1 to daysInMonth, year 1900–2100. It only checks numbers, not text format.
parseDate: text to Date. It runs sscanf, checks it got 3 numbers and no extra text, fills out, then calls validateDate. Returns 1 or 0.
Fix in Date.h before you start:

Add an include guard.
getTodayDate comment: it reads the system clock; it doesn't take input.
validateDate comment: the format question belongs to parseDate. Use YYYY-MM-DD.
Your "future implementation" list (date to text, weekday, daysBetween) is correct. Add those three once the six above work.

Done 13-11-2026 (written by Claude for Predictor):

dayNumber (static, only in Date.c): days since 01-01-1900, which gives 0. Adds 365 or 366 for each year from 1900, then daysInMonth for each month before d.m, then d - 1. It assumes a valid date.
daysBetween(a, b): dayNumber(b) - dayNumber(a). Negative if b is earlier. 05-10-2026 to 04-11-2026 gives 30.
weekday(d): (dayNumber(d) + 1) % 7, 0 = Sunday. 01-01-1900 was a Monday. 13-11-2026 gives 5 (Friday).
dateToText(d, out, size): writes DD-MM-YYYY with snprintf. PARAMETER_NOT_FOUND if out is NULL or size is below 11, otherwise SUCCESS. Date.c now includes Errors.h for these codes.
