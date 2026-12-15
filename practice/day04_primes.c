/* Day 4: list the prime numbers up to a limit
 *
 * Uses the Sieve of Eratosthenes, an old and fast idea:
 *   1. Write down all the numbers from 2 to the limit.
 *   2. Take the first number that is not crossed out: it is prime.
 *   3. Cross out all its multiples (they cannot be prime).
 *   4. Repeat step 2 and 3 until you have gone past sqrt(limit).
 *
 * Shows: an array of 0/1 flags, nested loops, and why we can stop
 *        at p * p <= limit (a smaller factor would already have
 *        crossed the number out).
 * Compare with day03_prime_checker.c, which tests one number at a time.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */

#define MAX_LIMIT 100000

/* is_prime[n] is 1 while n could still be prime, 0 once crossed out.
 * It is a global array, so it starts as all zeros and is not on the
 * (small) stack.                                                   */
int is_prime[MAX_LIMIT + 1];

/* Ask for a whole number between min and max (same idea as above). */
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
    int limit = ask_whole("List the primes up to (2-100000): ", 2, MAX_LIMIT);

    for (int n = 2; n <= limit; n++) {
        is_prime[n] = 1;                  /* everyone is a candidate */
    }

    for (int p = 2; p * p <= limit; p++) {
        if (is_prime[p]) {
            /* Cross out p*p, p*p+p, p*p+2p, ... (smaller multiples of p
             * were already crossed out by smaller primes).            */
            for (int m = p * p; m <= limit; m += p) {
                is_prime[m] = 0;
            }
        }
    }

    int count = 0;
    int last = 0;
    printf("\nPrime numbers up to %d:\n", limit);
    for (int n = 2; n <= limit; n++) {
        if (is_prime[n]) {
            printf("%7d", n);
            count++;
            last = n;
            if (count % 10 == 0) {
                printf("\n");              /* 10 numbers per line */
            }
        }
    }
    if (count % 10 != 0) {
        printf("\n");
    }

    printf("\nFound %d %s. The largest is %d.\n",
           count, count == 1 ? "prime" : "primes", last);
    return 0;
}
