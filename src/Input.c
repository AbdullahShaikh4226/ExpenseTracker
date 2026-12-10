#include"Input.h"
#include"CategoryList.h"    // strEqualIgnoreCase, for readYesNo
#include<stdio.h>
#include<string.h>


static void eatRestOfLine(void){

    // throws away what is left of a line that was too long, so the next read starts on the next line
    // same job as the too-long part of getRow in Storage.c

    int c = fgetc(stdin);
    while(c != '\n' && c != EOF)
        c = fgetc(stdin);
}


int readLine(const char* prompt, char* buf, int size){

    if(buf == NULL || size < 2)
        return PARAMETER_NOT_FOUND;

    buf[0] = '\0';                      // so a failed read never leaves old text in buf

    if(prompt != NULL){
        printf("%s", prompt);
        fflush(stdout);                 // without this the prompt can show up only after the user has typed
    }

    if(fgets(buf, size, stdin) == NULL){
        buf[0] = '\0';
        return END_OF_INPUT;            // Ctrl+Z, or the end of a file used as input
    }

    if(strchr(buf, '\n') == NULL && !feof(stdin))      // no newline and the input is not over: the line was longer than buf
        eatRestOfLine();

    buf[strcspn(buf, "\r\n")] = '\0';   // drop the newline fgets keeps
    return SUCCESS;
}


int cleanText(char* buf){

    if(buf == NULL)
        return PARAMETER_NOT_FOUND;

    // spaces at the start: find the first real character and move the text left
    int start = 0;
    while(buf[start] == ' ' || buf[start] == '\t')
        start++;
    if(start > 0)
        memmove(buf, buf + start, strlen(buf + start) + 1);     // + 1 moves the '\0' too

    // spaces at the end: cut them off one by one
    int len = (int)strlen(buf);
    while(len > 0 && (buf[len - 1] == ' ' || buf[len - 1] == '\t')){
        buf[len - 1] = '\0';
        len--;
    }

    // a comma would start a new column in the CSV files
    for(int i = 0; buf[i] != '\0'; i++){
        if(buf[i] == ',')
            buf[i] = ';';
    }

    return SUCCESS;
}


int textToInt(const char* text, int* out){

    if(text == NULL || out == NULL)
        return 0;

    // more than 9 digits does not fit in an int, sscanf would give a wrong number
    int digits = 0;
    for(int i = 0; text[i] != '\0'; i++){
        if(text[i] >= '0' && text[i] <= '9')
            digits++;
    }
    if(digits > 9)
        return 0;

    int value = 0;
    int used = 0;                       // how many characters sscanf read

    if(sscanf(text, "%d%n", &value, &used) != 1)
        return 0;

    // only spaces may come after the number, so "7x" and "7.5" are rejected
    for(int i = used; text[i] != '\0'; i++){
        if(text[i] != ' ' && text[i] != '\t')
            return 0;
    }

    *out = value;
    return 1;
}


int textToAmount(const char* text, double* out){

    if(text == NULL || out == NULL)
        return 0;

    // walk the text by hand first: spaces, digits, at most one dot, digits, spaces, and nothing else
    // this rejects "-5", "+5", "1e3", "inf" and "nan", which sscanf alone would accept
    int i = 0;
    int before = 0;                     // digits before the dot
    int after = 0;                      // digits after the dot

    while(text[i] == ' ' || text[i] == '\t')
        i++;

    while(text[i] >= '0' && text[i] <= '9'){
        before++;
        i++;
    }

    if(text[i] == '.'){
        i++;
        while(text[i] >= '0' && text[i] <= '9'){
            after++;
            i++;
        }
    }

    while(text[i] == ' ' || text[i] == '\t')
        i++;

    if(text[i] != '\0')                 // something else is in the text
        return 0;
    if(before + after == 0)             // no digit at all: "" or "."
        return 0;
    if(after > 2)                       // the CSV keeps 2 decimals, 12.345 would be rounded
        return 0;

    double value = 0;
    if(sscanf(text, "%lf", &value) != 1)
        return 0;

    if(value <= 0 || value > INPUT_MAX_AMOUNT)
        return 0;

    *out = value;
    return 1;
}


int readInt(const char* prompt, int min, int max, int* out){

    if(out == NULL)
        return PARAMETER_NOT_FOUND;
    if(min > max)
        return INVALID_NUMBER;

    char line[INPUT_LINE];
    int value;
    int status;

    while(1){

        status = readLine(prompt, line, INPUT_LINE);
        if(status != SUCCESS)           // END_OF_INPUT goes up, asking again would loop forever
            return status;

        if(textToInt(line, &value) && value >= min && value <= max){
            *out = value;
            return SUCCESS;
        }

        printf("Enter a whole number from %d to %d\n", min, max);
    }
}


int readAmount(const char* prompt, double* out){

    if(out == NULL)
        return PARAMETER_NOT_FOUND;

    char line[INPUT_LINE];
    double value;
    int status;

    while(1){

        status = readLine(prompt, line, INPUT_LINE);
        if(status != SUCCESS)
            return status;

        if(textToAmount(line, &value)){
            *out = value;
            return SUCCESS;
        }

        printf("Enter an amount above 0, at most 2 decimals\n");
    }
}


int readDate(const char* prompt, Date today, Date* out){

    if(out == NULL)
        return PARAMETER_NOT_FOUND;
    if(!validateDate(today))            // with a bad today every typed date would be "in the future"
        return INVALID_DATE;

    char line[INPUT_LINE];
    Date value;
    int status;

    while(1){

        status = readLine(prompt, line, INPUT_LINE);
        if(status != SUCCESS)
            return status;

        cleanText(line);                // so a line of only spaces counts as empty

        if(line[0] == '\0'){            // only Enter: today
            *out = today;
            return SUCCESS;
        }

        if(parseDate(line, &value) && dateKey(value) <= dateKey(today)){
            *out = value;
            return SUCCESS;
        }

        printf("Enter a date as DD-MM-YYYY, not in the future\n");
    }
}


int readYesNo(const char* prompt, int* out){

    if(out == NULL)
        return PARAMETER_NOT_FOUND;

    char line[INPUT_LINE];
    int status;

    while(1){

        status = readLine(prompt, line, INPUT_LINE);
        if(status != SUCCESS)
            return status;

        cleanText(line);                // " y " is still yes

        if(strEqualIgnoreCase(line, "y") || strEqualIgnoreCase(line, "yes")){
            *out = 1;
            return SUCCESS;
        }
        if(strEqualIgnoreCase(line, "n") || strEqualIgnoreCase(line, "no")){
            *out = 0;
            return SUCCESS;
        }

        printf("Type y or n\n");
    }
}


int readText(const char* prompt, char* buf, int size, int required){

    if(buf == NULL || size < 2)
        return PARAMETER_NOT_FOUND;

    buf[0] = '\0';

    char line[INPUT_LINE];
    int status;

    while(1){

        status = readLine(prompt, line, INPUT_LINE);
        if(status != SUCCESS)
            return status;

        cleanText(line);

        if(required && line[0] == '\0'){
            printf("This cannot be empty\n");
            continue;
        }

        snprintf(buf, size, "%s", line);    // cut at size - 1 characters
        cleanText(buf);                     // the cut can leave a space at the end
        return SUCCESS;
    }
}
