/* Day 3: palindrome number
 *
 * A palindrome reads the same forwards and backwards: 121, 4554, 7.
 * We build the reversed number one digit at a time:
 *   n % 10 is the last digit, n / 10 removes it.
 *
 * Shows: a while loop and the digit tricks with % and /.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */

/* Ask for a whole number between min and max. Asks again if the
 * input is not a whole number, has extra text, or is out of range. */
long ask_whole(const char *question, long min, long max)
{
    char line[100];
    long value;
    char extra;

    while (1) {
        printf("%s", question);
        if (fgets(line, sizeof line, stdin) == NULL) {
            printf("\nNo input. Stopping.\n");
            exit(1);
        }
        if (sscanf(line, "%ld %c", &value, &extra) == 1
            && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a whole number from %ld to %ld.\n", min, max);
    }
}

int main(void)
{
    long n = ask_whole("Type a whole number (0 to 1000000000): ", 0, 1000000000L);
    long rest = n;
    long reversed = 0;

    while (rest > 0) {
        reversed = reversed * 10 + rest % 10;   /* take the last digit */
        rest = rest / 10;                       /* and drop it         */
    }

    printf("\nReversed: %ld\n", reversed);
    if (reversed == n) {
        printf("%ld is a palindrome.\n", n);
    } else {
        printf("%ld is not a palindrome.\n", n);
    }
    return 0;
}
