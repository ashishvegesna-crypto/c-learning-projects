/* Day 3: turn seconds into hours, minutes and seconds
 *
 * Example: 3725 seconds = 1 hour, 2 minutes, 5 seconds
 *   hours   = seconds / 3600          (whole-number division)
 *   minutes = (seconds % 3600) / 60   (what is left after the hours)
 *   secs    = seconds % 60            (what is left after the minutes)
 *
 * Shows: integer division and the % (remainder) operator.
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
    /* Up to 999999 seconds, a bit over 11 days. */
    double input = ask_number("Number of seconds (whole number): ", 0, 999999);

    long total = (long)input;
    if (total != input) {
        printf("Please use a whole number of seconds, like 3725.\n");
        return 1;
    }

    long hours = total / 3600;
    long minutes = (total % 3600) / 60;
    long seconds = total % 60;

    printf("\n%ld second(s) = %ld hour(s), %ld minute(s), %ld second(s)\n",
           total, hours, minutes, seconds);
    printf("As a clock: %02ld:%02ld:%02ld\n", hours, minutes, seconds);
    return 0;
}
