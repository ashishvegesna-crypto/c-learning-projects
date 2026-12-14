/* Day 3: is a year a leap year?
 *
 * The rules:
 *   - divisible by 400  -> leap year   (2000)
 *   - divisible by 100  -> NOT a leap year (1900)
 *   - divisible by 4    -> leap year   (2024)
 *   - everything else   -> not a leap year
 *
 * Shows: the % (remainder) operator, && and ||, and a function
 *        that returns 1 for "yes" and 0 for "no".
 */

#include <stdio.h>

int is_leap_year(int year)
{
    return (year % 400 == 0) || (year % 4 == 0 && year % 100 != 0);
}

int main(void)
{
    char line[100];
    int year;
    char extra;

    printf("Type a year (1 to 9999): ");
    if (fgets(line, sizeof line, stdin) == NULL
        || sscanf(line, "%d %c", &year, &extra) != 1
        || year < 1 || year > 9999) {
        printf("Please type a whole number from 1 to 9999, like 2024.\n");
        return 1;
    }

    if (is_leap_year(year)) {
        printf("%d is a leap year (366 days).\n", year);
    } else {
        printf("%d is not a leap year (365 days).\n", year);
    }
    return 0;
}
