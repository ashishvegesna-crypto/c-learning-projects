/* Day 3: factorial
 *
 * n! = 1 x 2 x 3 x ... x n      (for example 5! = 120, and 0! = 1)
 *
 * Shows: a for loop that multiplies, and why the limit is 20:
 * 21! is too big for even an unsigned long long (about 1.8 x 10^19
 * is its largest value), so C would silently give a wrong answer.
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
    int n = (int)ask_whole("Factorial of (0 to 20): ", 0, 20);
    unsigned long long result = 1;

    printf("\n%d! = ", n);
    if (n == 0) printf("(nothing to multiply, so by definition) ");
    for (int i = 1; i <= n; i++) {
        result *= i;
        printf("%d%s", i, i < n ? " x " : " = ");
    }
    printf("%llu\n", result);
    return 0;
}
