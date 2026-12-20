/* Day 9: the bits inside a float, seen through a union
 *
 * A union keeps all its members in the same bytes (see day07_shapes.c).
 * Here one member is a float and the other is a 32-bit whole number, so
 * we can store a float and then read the very same 32 bits as a number,
 * and pick them apart with >> and & like in day06_bits.c.
 *
 * A float (IEEE 754, used by nearly every computer) has 3 parts:
 *   1 bit   sign       0 = plus, 1 = minus
 *   8 bits  exponent   the power of 2, stored with 127 added
 *   23 bits mantissa   the bits after the point in 1.xxxxx (binary)
 * value = (-1)^sign x 1.mantissa x 2^(exponent - 127)
 *
 * Most decimals, such as 0.1, have no exact binary form (like 1/3 in
 * decimal), so the float keeps the closest value it can. That is why
 * 0.1 + 0.2 == 0.3 can be false, and why money in this project is kept
 * in whole paise instead of float.
 *
 * Shows: a union of a float, a uint32_t and 4 bytes, shifting and masking
 *        to pull out bit fields, rebuilding the value from its parts, and
 *        float.h limits.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit, strtod */
#include <string.h>   /* strchr, strcspn */
#include <stdint.h>   /* uint32_t: exactly 32 bits */
#include <float.h>    /* FLT_MAX, FLT_EPSILON */

typedef union {
    float f;
    uint32_t bits;
    unsigned char byte[4];
} FloatBits;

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

/* Print bits from high down to low, count of them, starting at bit top. */
void print_bits(uint32_t value, int top, int count)
{
    for (int i = top; i > top - count; i--) {
        putchar((value >> i) & 1u ? '1' : '0');
    }
}

void explain(float number)
{
    FloatBits u;
    u.f = number;

    uint32_t sign = u.bits >> 31;                 /* the top bit */
    uint32_t exponent = (u.bits >> 23) & 0xFFu;   /* the next 8 bits */
    uint32_t mantissa = u.bits & 0x7FFFFFu;       /* the low 23 bits */

    printf("\n  As a float it is %.9g\n", u.f);
    printf("  The 32 bits:  ");
    print_bits(u.bits, 31, 1);
    printf(" ");
    print_bits(u.bits, 30, 8);
    printf(" ");
    print_bits(u.bits, 22, 23);
    printf("\n                s exponent mantissa\n");
    printf("  In hex: 0x%08lX. Bytes in memory, first to last:", (unsigned long)u.bits);
    for (int i = 0; i < 4; i++) {
        printf(" %02X", u.byte[i]);
    }
    printf("\n  (%s: this computer keeps the %s byte first)\n",
           u.byte[0] == (u.bits & 0xFFu) ? "little-endian" : "big-endian",
           u.byte[0] == (u.bits & 0xFFu) ? "lowest" : "highest");

    printf("  Sign: %lu, so it is %s.\n", (unsigned long)sign, sign ? "minus" : "plus");
    if (exponent == 255) {
        printf("  Exponent: all 1s, which is kept for %s.\n",
               mantissa == 0 ? "infinity" : "NaN (not a number)");
        return;
    }

    /* Rebuild the value from the three parts, with doubles so it is exact. */
    double value;
    int power;
    if (exponent == 0) {
        /* Tiny numbers (and zero) have no hidden 1 in front. */
        value = mantissa / 8388608.0;             /* 8388608 = 2^23 */
        power = -126;
        printf("  Exponent: 0, kept for zero and very tiny numbers: 0.mantissa x 2^-126.\n");
    } else {
        value = 1.0 + mantissa / 8388608.0;
        power = (int)exponent - 127;
        printf("  Exponent: %lu - 127 = %d\n", (unsigned long)exponent, power);
    }
    printf("  Mantissa: %lu / 2^23, so the number is %s%.9g x 2^%d\n", (unsigned long)mantissa,
           sign ? "-" : "", value, power);
    for (int i = 0; i < power; i++) {
        value *= 2;
    }
    for (int i = 0; i > power; i--) {
        value /= 2;
    }
    if (sign) {
        value = -value;
    }
    printf("  Rebuilt from the bits: %.20g\n", value);
    printf("  %s\n", value == (double)u.f ? "That is exactly the value the float holds."
                                          : "THAT DOES NOT MATCH.");
}

void surprises(void)
{
    float a = 0.1f, b = 0.2f, c = 0.3f;
    double da = 0.1, db = 0.2, dc = 0.3;

    printf("\nSome surprises:\n");
    printf("  float:  0.1 + 0.2 == 0.3 is %s\n", a + b == c ? "true" : "false");
    printf("  double: 0.1 + 0.2 == 0.3 is %s (0.1 + 0.2 = %.17g)\n",
           da + db == dc ? "true" : "false", da + db);
    printf("  Whether == works depends on how each number happens to round,\n"
           "  so compare with a small allowed difference instead.\n");

    float big = 16777216.0f;                      /* 2^24 */
    printf("  16777216 + 1 as a float is %.0f: only 24 bits fit, so the 1 is lost.\n",
           big + 1.0f);

    float sum = 0.0f;
    for (int i = 0; i < 1000; i++) {
        sum += 0.1f;
    }
    printf("  Adding 0.1 a thousand times gives %.6f, not 100.\n", sum);
    printf("  The smallest step after 1 is %g (FLT_EPSILON), and the biggest float is %g.\n",
           FLT_EPSILON, FLT_MAX);
}

int main(void)
{
    char line[100];

    printf("The bits inside a float (sizeof(float) is %d bytes, sizeof(FloatBits) is %d)\n",
           (int)sizeof(float), (int)sizeof(FloatBits));
    surprises();
    while (1) {
        read_line("\nType a number such as 0.1, -6.25 or 3e8 (Enter for 0.1, q to quit): ",
                  line, sizeof line);
        if (line[0] == 'q' || line[0] == 'Q') {
            break;
        }
        if (line[0] == '\0') {
            explain(0.1f);
            continue;
        }
        char *end;
        double d = strtod(line, &end);
        while (*end == ' ') {
            end++;
        }
        if (end == line || *end != '\0') {
            printf("  Please type one number, such as 2.5 or -0.75.\n");
            continue;
        }
        /* inf and nan can be typed too; a finite number must fit in a float. */
        if (d == d && d <= DBL_MAX && d >= -DBL_MAX && (d > FLT_MAX || d < -FLT_MAX)) {
            printf("  That is too big for a float (the biggest is about %g).\n", FLT_MAX);
            continue;
        }
        explain((float)d);
    }
    printf("Bye!\n");
    return 0;
}
