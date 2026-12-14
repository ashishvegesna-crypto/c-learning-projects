/* Day 3: find the largest of three numbers
 *
 * Idea: assume the first number is the largest, then compare it
 * with each of the others and keep the bigger one.
 *
 * Shows: a function that returns the bigger of two numbers,
 *        and noticing when numbers are equal.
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
        /* We want exactly 1 thing read, so "50abc" is not accepted. */
        if (sscanf(line, "%lf %c", &value, &extra) == 1
            && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a number from %g to %g.\n", min, max);
    }
}

double bigger(double a, double b)
{
    return a > b ? a : b;
}

int main(void)
{
    double a = ask_number("First number:  ", -999999, 999999);
    double b = ask_number("Second number: ", -999999, 999999);
    double c = ask_number("Third number:  ", -999999, 999999);

    double largest = bigger(a, bigger(b, c));

    if (a == b && b == c) {
        printf("\nAll three numbers are equal (%g).\n", a);
    } else {
        printf("\nThe largest number is %g.\n", largest);
        int times = (a == largest) + (b == largest) + (c == largest);
        if (times > 1) {
            printf("It appears more than once.\n");
        }
    }
    return 0;
}
