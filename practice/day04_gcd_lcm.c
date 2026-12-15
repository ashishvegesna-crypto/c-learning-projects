/* Day 4: greatest common divisor (GCD) and least common multiple (LCM)
 *
 * GCD = the biggest number that divides both numbers exactly.
 * LCM = the smallest number that both numbers divide exactly.
 *
 * Euclid's idea for the GCD (over 2000 years old): the GCD of a and b
 * stays the same if we replace a by the remainder of a / b.
 * Repeat until the remainder is 0; the last non-zero number is the GCD.
 *     e.g. 48 and 18 -> 18 and 12 -> 12 and 6 -> 6 and 0 -> GCD is 6
 * Then:  LCM = a / GCD * b   (dividing first keeps the number smaller)
 *
 * Shows: a while loop with %, long long for big results, and
 *        a function that returns a value.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */

#define MAX_NUMBER 1000000000LL     /* one billion: the LCM still fits */

/* Ask for a whole number between min and max (same idea as above). */
long long ask_whole(const char *question, long long min, long long max)
{
    char line[100];
    long long value;
    char extra;

    while (1) {
        printf("%s", question);
        if (fgets(line, sizeof line, stdin) == NULL) {
            printf("\nNo input. Stopping.\n");
            exit(1);
        }
        if (sscanf(line, "%lld %c", &value, &extra) == 1
            && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a whole number from %lld to %lld.\n", min, max);
    }
}

/* Euclid's algorithm. Prints every step so you can follow it. */
long long gcd(long long a, long long b)
{
    while (b != 0) {
        printf("  %lld = %lld x %lld + %lld\n", a, a / b, b, a % b);
        long long remainder = a % b;
        a = b;
        b = remainder;
    }
    return a;
}

int main(void)
{
    long long a = ask_whole("First number (1-1000000000): ", 1, MAX_NUMBER);
    long long b = ask_whole("Second number (1-1000000000): ", 1, MAX_NUMBER);

    printf("\nSteps of Euclid's algorithm:\n");
    long long g = gcd(a, b);
    long long l = a / g * b;     /* the biggest possible answer is 10^18 */

    printf("\nGCD of %lld and %lld = %lld\n", a, b, g);
    printf("LCM of %lld and %lld = %lld\n", a, b, l);
    printf("Check: GCD x LCM = %lld and %lld x %lld = %lld\n",
           g * l, a, b, a * b);
    if (g == 1) {
        printf("The GCD is 1, so the two numbers are coprime.\n");
    }
    return 0;
}
