Include <stdlib.h>, <stdio.h> and <ctype.h>. The cat functions check l first, and those taking name check it too. Return PARAMETER_NOT_FOUND if either is NULL.

1. strEqualIgnoreCase

Need: every name match uses it, and filterCategory will too.
Returns: 1 or 0, like isLeapYear. It's a yes/no answer, not a status. Return 0 if either pointer is NULL.
Steps:
Walk both strings together with one index.
Compare tolower((unsigned char)c) for each character, and return 0 on a difference.
After the loop, return 1 only if both strings ended together. Otherwise "Food" would match "Foodie".
2. catFind

Need: gets a category without creating one.
Steps:
Set l->result = NULL.
Walk from HEAD, comparing with strEqualIgnoreCase.
On a match, set l->result and return SUCCESS.
After the loop, return CATEGORY_NOT_FOUND.
3. catFindOrCreate

Need: called for every new expense, so a new category needs no setup.
Steps:
Call catFind. On SUCCESS, return, because result is already set.
Stop on any error other than CATEGORY_NOT_FOUND.
malloc a node. On failure, return MEM_ALLOCATION_FAIL.
Copy name with snprintf, like createNode does. Set numbers and flags to 0, and NEXT to NULL.
If HEAD is NULL, the node becomes HEAD. Otherwise walk to the last node and link it there.
Do count++, set result, and return SUCCESS.
4. catSetBudget

Need: used by the menu and when loading budgets.csv.
Steps:
If amount < 0, return INVALID_AMOUNT. Check this first, so a bad amount can't create a category.
Call catFindOrCreate, and return its code on failure.
Set budget on l->result.
Clear both alert flags, so alerts are checked again against the new limit.
5. catGetByIndex

Need: the menu shows "1. Food 2. Rent", and the user picks a number.
Steps:
Set l->result = NULL.
If i < 1 or i > count, return CATEGORY_NOT_FOUND.
Start at HEAD and move i - 1 times.
Set result and return SUCCESS.
6. catPrint

Need: shows the numbered list and the budget screen.
Steps:
Keep a counter from 1 while walking.
Print the number, name, spent, budget and percent used.
If budget is 0, print "no budget" and skip the percent. This avoids dividing by 0.
7. catResetMonth

Need: spent covers one month, so it restarts when the month changes.
Steps: walk every node and set spent, alerted80 and alerted100 to 0. Keep the budgets.
8. catFree

Need: frees everything at exit.
Steps: same as listFree: save NEXT before each free. Then set HEAD and result to NULL, and count to 0.