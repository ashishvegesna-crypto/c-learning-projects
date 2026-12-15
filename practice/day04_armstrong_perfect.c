/* Day 4: special numbers (Armstrong and perfect)
 *
 * Armstrong number: the sum of its digits, each raised to the power
 *   of the number of digits, gives the number back.
 *     153 = 1^3 + 5^3 + 3^3 = 1 + 125 + 27
 * Perfect number: equal to the sum of the numbers that divide it
 *   exactly, not counting itself.
 *     28 = 1 + 2 + 4 + 7 + 14
 *
 * Shows: functions that return 1 or 0 (true or false), a loop with %
 *        and /, and no maths library: powers are done with a loop.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */

#define LIMIT 100000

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

/* base to the power of exponent, using a loop (no math library). */
long power(int base, int exponent)
{
    long result = 1;
    for (int i = 0; i < exponent; i++) {
        result *= base;
    }
    return result;
}

/* 1 if n is an Armstrong number, otherwise 0. */
int is_armstrong(int n)
{
    int digits = 0;
    for (int rest = n; rest > 0; rest /= 10) {
        digits++;                             /* count the digits */
    }

    long total = 0;
    for (int rest = n; rest > 0; rest /= 10) {
        total += power(rest % 10, digits);    /* rest % 10 = last digit */
    }
    return total == n;
}

/* 1 if n is a perfect number, otherwise 0. */
int is_perfect(int n)
{
    if (n < 2) {
        return 0;
    }
    int total = 1;                            /* 1 divides everything */
    /* Divisors come in pairs (d and n / d), so we only go up to the
     * square root: d * d <= n. */
    for (int d = 2; d * d <= n; d++) {
        if (n % d == 0) {
            total += d;
            if (d != n / d) {
                total += n / d;               /* the partner divisor */
            }
        }
    }
    return total == n;
}

int main(void)
{
    int n = ask_whole("Type a number (1-100000): ", 1, LIMIT);

    printf("\n%d is %san Armstrong number.\n", n, is_armstrong(n) ? "" : "not ");
    printf("%d is %sa perfect number.\n", n, is_perfect(n) ? "" : "not ");

    printf("\nArmstrong numbers up to %d:", n);
    for (int i = 1; i <= n; i++) {
        if (is_armstrong(i)) {
            printf(" %d", i);
        }
    }
    printf("\nPerfect numbers up to %d:", n);
    int found = 0;
    for (int i = 1; i <= n; i++) {
        if (is_perfect(i)) {
            printf(" %d", i);
            found++;
        }
    }
    if (found == 0) {
        printf(" none");
    }
    printf("\n");
    return 0;
}
