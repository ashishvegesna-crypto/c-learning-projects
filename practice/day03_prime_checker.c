/* Day 3: is it a prime number?
 *
 * A prime has exactly two factors: 1 and itself (2, 3, 5, 7, 11 ...).
 * 1 is not prime. We try every divisor from 2 up to the square root,
 * because if a number has a factor, it has one that small.
 *
 * Shows: a for loop that stops early with break, and % to test
 *        whether one number divides another exactly.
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
    long n = ask_whole("Type a whole number from 1 to 1000000000: ", 1, 1000000000L);
    long divisor = 0;                    /* 0 means "none found yet" */

    for (long d = 2; d * d <= n; d++) {
        if (n % d == 0) {
            divisor = d;
            break;                       /* one factor is enough */
        }
    }

    if (n == 1) {
        printf("1 is not a prime number (and not composite either).\n");
    } else if (divisor == 0) {
        printf("%ld is a prime number.\n", n);
    } else {
        printf("%ld is not prime: %ld x %ld = %ld.\n", n, divisor, n / divisor, n);
    }

    /* Bonus: list the primes up to 50 so you can check the answer. */
    printf("\nPrimes up to 50:");
    for (int i = 2; i <= 50; i++) {
        int is_prime = 1;
        for (int d = 2; d * d <= i; d++) {
            if (i % d == 0) {
                is_prime = 0;
                break;
            }
        }
        if (is_prime) printf(" %d", i);
    }
    printf("\n");
    return 0;
}
