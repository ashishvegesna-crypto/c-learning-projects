/* Day 3: split a restaurant bill with a tip between friends
 *
 * Shows: a helper function that asks for a number again and again
 *        until the answer is valid, and printf with %.2f for money.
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
        /* We want exactly 1 thing read, so "50abc" is not accepted
         * (sscanf would also read the 'a' into extra and return 2). */
        if (sscanf(line, "%lf %c", &value, &extra) == 1
            && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a number from %g to %g.\n", min, max);
    }
}

int main(void)
{
    double bill = ask_number("Total bill: ", 0.01, 100000);
    double tip_percent = ask_number("Tip in percent (for example 10): ", 0, 100);
    double friends_input;
    int friends;

    /* A number of friends like 2.5 makes no sense: ask again. */
    do {
        friends_input = ask_number("Number of friends (whole number): ", 1, 100);
        friends = (int)friends_input;
        if (friends != friends_input) {
            printf("  Friends must be a whole number.\n");
        }
    } while (friends != friends_input);

    double tip = bill * tip_percent / 100;
    double total = bill + tip;
    double each = total / friends;

    printf("\nBill:       %10.2f\n", bill);
    printf("Tip (%g%%):  %10.2f\n", tip_percent, tip);
    printf("Total:      %10.2f\n", total);
    printf("Each of %d pays %.2f\n", friends, each);
    return 0;
}
