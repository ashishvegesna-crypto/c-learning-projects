/* Day 6: working with single bits
 *
 * Shows: & (and), | (or), ^ (xor), ~ (not), << and >> (shifts), and how
 *        to check, set, clear and flip one bit with a mask.
 * The numbers are 8 bits wide here, so they go from 0 to 255.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn */

/* Read one line. Stops the program if the input has ended. */
void read_line(const char *question, char *line, int size)
{
    printf("%s", question);
    if (fgets(line, size, stdin) == NULL) {
        printf("\nNo input. Stopping.\n");
        exit(1);
    }
    if (strchr(line, '\n') == NULL) {
        /* The line was too long: throw away the rest of it. */
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    line[strcspn(line, "\n")] = '\0';
}

/* Ask for a whole number between min and max, again until it is valid. */
int ask_whole(const char *question, int min, int max)
{
    char line[100];
    int value;
    char extra;

    while (1) {
        read_line(question, line, sizeof line);
        if (sscanf(line, "%d %c", &value, &extra) == 1 && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a whole number from %d to %d.\n", min, max);
    }
}

void show(const char *label, unsigned int n)
{
    printf("  %-12s", label);
    for (int bit = 7; bit >= 0; bit--) {
        printf("%u", (n >> bit) & 1u);
        if (bit == 4) {
            printf(" ");
        }
    }
    printf("  = %u\n", n);
}

int count_ones(unsigned int n)
{
    int ones = 0;
    while (n != 0) {
        ones += n & 1u;
        n >>= 1;
    }
    return ones;
}

int main(void)
{
    unsigned int a = (unsigned int)ask_whole("First number a (0 to 255): ", 0, 255);
    unsigned int b = (unsigned int)ask_whole("Second number b (0 to 255): ", 0, 255);
    int bit = ask_whole("Bit to change in a (0 = rightmost, 7 = leftmost): ", 0, 7);
    unsigned int mask = 1u << bit;

    printf("\nTwo numbers together\n");
    show("a", a);
    show("b", b);
    show("a & b", a & b);
    show("a | b", a | b);
    show("a ^ b", a ^ b);
    show("~a", ~a & 0xFFu);        /* keep only the lowest 8 bits */

    printf("\nOne bit of a (bit %d is %s)\n", bit, (a & mask) ? "1" : "0");
    show("mask", mask);
    show("set it", a | mask);
    show("clear it", a & ~mask);
    show("flip it", a ^ mask);

    printf("\na has %d bit%s set and is %s.\n", count_ones(a),
           count_ones(a) == 1 ? "" : "s", (a & 1u) ? "odd" : "even");
    /* A power of 2 has one bit set, so a & (a - 1) leaves nothing. */
    if (a != 0 && (a & (a - 1)) == 0) {
        printf("a is a power of 2.\n");
    } else {
        printf("a is not a power of 2.\n");
    }
    return 0;
}
