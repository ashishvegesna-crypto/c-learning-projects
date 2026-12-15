/* Day 4: show a number in binary, octal and hexadecimal
 *
 * A number can be written in different bases:
 *   binary (base 2) uses 0-1, octal (base 8) uses 0-7,
 *   hexadecimal (base 16) uses 0-9 and A-F.
 *
 * To convert to base b: divide by b again and again and keep the
 * remainders. The remainders, read from last to first, are the digits.
 *     e.g. 13 in binary: 13/2=6 r1, 6/2=3 r0, 3/2=1 r1, 1/2=0 r1
 *          read backwards: 1101
 * The program does this with a loop and then checks itself against
 * printf's own %o and %X.
 *
 * Shows: a while loop with / and %, a char array filled from the back,
 *        and unsigned long for larger numbers.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strcmp */

#define MAX_NUMBER 4294967295UL      /* biggest 32-bit number */

/* Ask for a whole number from 0 to MAX_NUMBER. Asks again on bad input. */
unsigned long ask_number(void)
{
    char line[100];
    long long value;
    char extra;

    while (1) {
        printf("Whole number (0 to 4294967295): ");
        if (fgets(line, sizeof line, stdin) == NULL) {
            printf("\nNo input. Stopping.\n");
            exit(1);
        }
        if (sscanf(line, "%lld %c", &value, &extra) == 1
            && value >= 0 && value <= (long long)MAX_NUMBER) {
            return (unsigned long)value;
        }
        printf("  Please type a whole number from 0 to 4294967295.\n");
    }
}

/* Write n in the given base into text (needs at least 33 characters).
 * We fill the array from the back, because the first remainder is the
 * LAST digit. The function returns where the digits start. */
const char *to_base(unsigned long n, int base, char *text)
{
    const char digits[] = "0123456789ABCDEF";
    int pos = 32;

    text[pos] = '\0';
    if (n == 0) {
        text[--pos] = '0';
    }
    while (n > 0) {
        text[--pos] = digits[n % base];
        n = n / base;
    }
    return text + pos;
}

int main(void)
{
    char text[33];
    unsigned long n = ask_number();

    printf("\nDecimal:     %lu\n", n);
    printf("Binary:      %s\n", to_base(n, 2, text));
    printf("Octal:       %s\n", to_base(n, 8, text));
    printf("Hexadecimal: %s\n", to_base(n, 16, text));

    /* Check our loop against printf (leading 0 / 0x are not printed). */
    char octal_check[40], hex_check[40];
    snprintf(octal_check, sizeof octal_check, "%lo", n);
    snprintf(hex_check, sizeof hex_check, "%lX", n);
    int octal_ok = strcmp(to_base(n, 8, text), octal_check) == 0;
    int hex_ok = strcmp(to_base(n, 16, text), hex_check) == 0;
    printf("\nCheck against printf: octal %s, hexadecimal %s\n",
           octal_ok ? "matches" : "DIFFERENT", hex_ok ? "matches" : "DIFFERENT");
    return 0;
}
