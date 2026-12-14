/* Day 3: Fibonacci numbers
 *
 * Each number is the sum of the two before it:
 *   0, 1, 1, 2, 3, 5, 8, 13, 21, ...
 *
 * Shows: a for loop that keeps two "previous" values and slides
 *        them forward, and why the limit is 92 terms: the sum of
 *        more terms is too big for an unsigned long long (largest
 *        value about 1.8 x 10^19), and C would quietly give a
 *        wrong answer.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */

/* Ask for a whole number between min and max. Asks again if the
 * input is not a whole number, has extra text, or is out of range. */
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
    int terms = ask_whole("How many Fibonacci numbers (1-92): ", 1, 92);
    unsigned long long a = 0;     /* the current number */
    unsigned long long b = 1;     /* the one after it   */
    unsigned long long sum = 0;

    printf("\n");
    for (int i = 1; i <= terms; i++) {
        printf("%2d: %llu\n", i, a);
        sum += a;
        unsigned long long next = a + b;   /* slide both forward */
        a = b;
        b = next;
    }

    printf("\nSum of these %d numbers: %llu\n", terms, sum);
    return 0;
}
