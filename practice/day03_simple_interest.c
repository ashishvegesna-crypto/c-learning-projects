/* Day 3: simple and compound interest
 *
 * Simple interest   = principal * rate * years / 100
 * Compound interest = principal * (1 + rate/100)^years - principal
 *   (the interest is added once a year, and then earns interest too)
 *
 * Shows: a year-by-year table made with a for loop, where each year's
 *        balance is the last year's balance times (1 + rate/100).
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */

/* Ask for a decimal number between min and max. Asks again if the
 * input is not a number, has extra text, or is out of range.      */
double ask_number(const char *question, double min, double max)
{
    char line[100];
    double value;
    char extra;

    while (1) {
        printf("%s", question);
        if (fgets(line, sizeof line, stdin) == NULL) {
            printf("\nNo input. Stopping.\n");
            exit(1);
        }
        if (sscanf(line, "%lf %c", &value, &extra) == 1
            && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a number from %g to %g.\n", min, max);
    }
}

/* Ask for a whole number between min and max (same idea as above). */
int ask_whole(const char *question, int min, int max)
{
    char line[100];
    int value;
    char extra;

    while (1) {
        printf("%s", question);
        if (fgets(line, sizeof line, stdin) == NULL) {
            printf("\nNo input. Stopping.\n");
            exit(1);
        }
        if (sscanf(line, "%d %c", &value, &extra) == 1
            && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a whole number from %d to %d.\n", min, max);
    }
}

int main(void)
{
    double principal = ask_number("Amount in rupees: ", 1, 100000000);
    double rate      = ask_number("Interest rate per year (%): ", 0.01, 100);
    int years        = ask_whole("Number of years (1-50): ", 1, 50);

    double simple   = principal * rate * years / 100;
    double balance  = principal;         /* grows a little every year */

    printf("\nYear   Simple total   Compound total\n");
    for (int y = 1; y <= years; y++) {
        balance = balance * (1 + rate / 100);
        printf("%4d %14.2f %16.2f\n", y,
               principal + principal * rate * y / 100, balance);
    }
    double compound = balance - principal;

    printf("\nSimple interest:   Rs %.2f\n", simple);
    printf("Compound interest: Rs %.2f\n", compound);
    printf("Compounding earns Rs %.2f more.\n", compound - simple);
    return 0;
}
