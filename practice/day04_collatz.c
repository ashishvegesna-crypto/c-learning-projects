/* Day 4: the Collatz sequence
 *
 * Start with any positive whole number, then repeat:
 *     if it is even, divide it by 2
 *     if it is odd, multiply it by 3 and add 1
 * Nobody has ever found a start that does not end at 1, but nobody
 * has proved it either. It is still an open problem in maths!
 *     6 -> 3 -> 10 -> 5 -> 16 -> 8 -> 4 -> 2 -> 1
 *
 * Shows: a while loop, even/odd with %, unsigned long long (the
 *        numbers can climb far higher than the start), and finding
 *        the longest sequence with a second loop.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */

#define MAX_START 1000000

/* Ask for a whole number between min and max. */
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

/* How many steps does it take to reach 1? If show is 1, print the
 * numbers on the way, and the highest one at the end. */
int collatz_steps(int start, int show)
{
    unsigned long long n = (unsigned long long)start;
    unsigned long long highest = n;
    int steps = 0;

    if (show) {
        printf("%llu", n);
    }
    while (n != 1) {
        if (n % 2 == 0) {
            n = n / 2;
        } else {
            n = 3 * n + 1;
        }
        steps++;
        if (n > highest) {
            highest = n;
        }
        if (show) {
            printf(" -> %llu", n);
        }
    }
    if (show) {
        printf("\n\nSteps to reach 1: %d\nHighest number on the way: %llu\n",
               steps, highest);
    }
    return steps;
}

int main(void)
{
    int start = ask_whole("Start number (1-1000000): ", 1, MAX_START);

    /* A long sequence would flood the screen, so we show it only for
     * short ones. The step count is always shown. */
    int steps = collatz_steps(start, 0);
    if (steps <= 60) {
        collatz_steps(start, 1);
    } else {
        printf("%d takes %d steps to reach 1 (too long to list).\n", start, steps);
    }

    /* Which start up to this number has the longest sequence? */
    int best_start = 1;
    int best_steps = 0;
    for (int i = 1; i <= start; i++) {
        int s = collatz_steps(i, 0);
        if (s > best_steps) {
            best_steps = s;
            best_start = i;
        }
    }
    printf("\nUp to %d, the longest sequence starts at %d (%d steps).\n",
           start, best_start, best_steps);
    return 0;
}
