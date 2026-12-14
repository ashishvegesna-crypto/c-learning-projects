/* Day 3: break an amount in rupees into the fewest notes and coins
 *
 * Idea (a "greedy" method): start with the biggest note, use as many
 * as fit, then move on to the next smaller one with what is left.
 * For Indian denominations this always gives the fewest pieces.
 *
 * Shows: an array of values, a for loop over it, / and %.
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

int main(void)
{
    /* Biggest first. The loop below depends on this order. */
    const int values[] = { 500, 200, 100, 50, 20, 10, 5, 2, 1 };
    const int count = sizeof values / sizeof values[0];

    double input = ask_number("Amount in whole rupees (0 to 999999): ", 0, 999999);
    int amount = (int)input;
    if (amount != input) {
        printf("Please use a whole number of rupees, like 1234.\n");
        return 1;
    }

    printf("\nBreaking Rs %d into pieces:\n", amount);
    int remaining = amount;
    int pieces = 0;

    for (int i = 0; i < count; i++) {
        int how_many = remaining / values[i];
        remaining = remaining % values[i];
        if (how_many > 0) {
            printf("  Rs %3d %-5s x %d\n", values[i],
                   values[i] >= 10 ? "note" : "coin", how_many);
            pieces += how_many;
        }
    }

    printf("Total pieces: %d\n", pieces);
    return 0;
}
