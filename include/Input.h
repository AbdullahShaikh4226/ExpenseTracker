#ifndef INPUT_H
#define INPUT_H

#include"Errors.h"
#include"Date.h"
// <stdio.h>, <string.h> and CategoryList.h (strEqualIgnoreCase) only in Input.c

// Input is the only module that reads the keyboard. Never use scanf or getchar anywhere else
// every read function prints the prompt, reads one whole line with fgets, checks it, and asks again until the answer is valid
// every read function returns END_OF_INPUT (Errors.h, 112) once the input has ended (Ctrl+Z), so no loop runs forever

#define INPUT_LINE 256                  // the longest line that is read, the rest of a longer line is thrown away
#define INPUT_MAX_AMOUNT 10000000.0     // one crore, a bigger amount is treated as a typing mistake


int readLine(const char* prompt, char* buf, int size);
// prints prompt (NULL = no prompt), reads one line into buf without the "\r\n", cut at size - 1 characters
// SUCCESS, PARAMETER_NOT_FOUND if buf is NULL or size is below 2, END_OF_INPUT

int readInt(const char* prompt, int min, int max, int* out);
// *out = a whole number from min to max, asks again until it gets one
// SUCCESS, PARAMETER_NOT_FOUND, INVALID_NUMBER if min is above max, END_OF_INPUT

int readAmount(const char* prompt, double* out);
// *out = an amount that passes textToAmount, asks again until it gets one
// SUCCESS, PARAMETER_NOT_FOUND, END_OF_INPUT

int readDate(const char* prompt, Date today, Date* out);
// *out = today if the user only presses Enter, otherwise a real DD-MM-YYYY date that is not after today
// SUCCESS, PARAMETER_NOT_FOUND, INVALID_DATE if today is not a real date, END_OF_INPUT

int readYesNo(const char* prompt, int* out);
// *out = 1 for y or yes, 0 for n or no, upper or lower case
// SUCCESS, PARAMETER_NOT_FOUND, END_OF_INPUT

int readText(const char* prompt, char* buf, int size, int required);
// reads a line, cleans it with cleanText, cuts it at size - 1 characters. Pass 24 for a category and 64 for a note
// required = 1: an empty answer is asked again. required = 0: an empty answer gives ""
// SUCCESS, PARAMETER_NOT_FOUND, END_OF_INPUT

int cleanText(char* buf);
// removes the spaces at both ends and turns every comma into ; so the text can never break a CSV row
// "  lunch, office " becomes "lunch; office". SUCCESS, PARAMETER_NOT_FOUND


// the two below answer yes or no like parseDate: 1 = valid, 0 = not. *out is only filled when the answer is 1

int textToInt(const char* text, int* out);
// 1 if the whole text is one whole number: "7", " 7 " and "-3" yes, "7x", "7.5", "" and "abc" no

int textToAmount(const char* text, double* out);
// 1 if the whole text is an amount: only digits and one dot, at most 2 digits after the dot,
// above 0 and at most INPUT_MAX_AMOUNT. "250", "250.5" and "0.75" yes, "0", "-5", "12.345", "1e3" and "abc" no

#endif
