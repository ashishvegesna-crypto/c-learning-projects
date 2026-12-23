/* Day 12: a fraction calculator that never rounds
 *
 * A double cannot hold 1/3 exactly, so 1.0/3 * 3 is not always 1 in a
 * program. A fraction can: keep the top (numerator) and the bottom
 * (denominator) as two whole numbers in a struct, and every answer is
 * exact.
 *
 * Every fraction is kept in its simplest form, with the bottom above 0:
 * 6/-8 is stored as -3/4, by dividing both parts by their greatest
 * common divisor (Euclid's algorithm, as in day04_gcd_lcm.c).
 *
 *   adding:      1/6 + 3/10 = 5/30 + 9/30 = 14/30 = 7/15
 *                (the bottoms are made the same with their least common
 *                multiple, 30, not with 6 * 10 = 60, so the numbers stay
 *                small)
 *   multiplying: 4/9 * 3/8: cancel 4 with 8 and 3 with 9 first, so it is
 *                1/3 * 1/2 = 1/6
 *   dividing:    turn the second fraction upside down and multiply
 *
 * A long long only goes up to about 9.2 * 10^18, so every multiplication
 * and addition is checked BEFORE it is done, and an answer too big for a
 * long long is reported instead of coming out wrong.
 *
 * Each answer is also shown:
 * - as a mixed number: 7/2 = 3 1/2
 * - as a decimal, found by long division. The remainder is always less
 *   than the bottom, so sooner or later a remainder comes back, and from
 *   there the digits repeat for ever: 1/7 = 0.(142857), 5/6 = 0.8(3).
 *   An array (from calloc, as big as the bottom) remembers where each
 *   remainder was first seen.
 * - as Egyptian fractions, a sum of different fractions with 1 on top,
 *   the way fractions were written in ancient Egypt: 5/6 = 1/2 + 1/3.
 *   The greedy way takes the biggest 1/n that still fits each time.
 *
 * Shows: a struct passed and returned by value, gcd and lcm, checking
 *        for overflow, parsing by hand, and calloc and free.
 */

#include <stdio.h>
#include <stdlib.h>   /* calloc, free, llabs */
#include <string.h>   /* strchr, strcspn, strspn */
#include <ctype.h>    /* isdigit */
#include <limits.h>   /* LLONG_MAX */

#define MAX_PART 1000000000000000LL   /* 10^15: the biggest number typed */
#define MAX_REPEAT_BOTTOM 1000000     /* look for repeating digits up to this */
#define SHOWN_DIGITS 60
#define EGYPTIAN_TERMS 10

typedef struct {
    long long top;      /* numerator */
    long long bottom;   /* denominator, always above 0 */
} Fraction;

/* ---------- checked arithmetic ---------- */

/* Multiply or add only if the answer fits in a long long. Every number
 * here is kept above -LLONG_MAX, so llabs is always safe. */
int multiply_ok(long long a, long long b, long long *answer)
{
    if (a != 0 && llabs(b) > LLONG_MAX / llabs(a)) {
        return 0;
    }
    *answer = a * b;
    return 1;
}

int add_ok(long long a, long long b, long long *answer)
{
    if ((b > 0 && a > LLONG_MAX - b) || (b < 0 && a < -LLONG_MAX - b)) {
        return 0;
    }
    *answer = a + b;
    return 1;
}

long long gcd(long long a, long long b)
{
    a = llabs(a);
    b = llabs(b);
    while (b != 0) {
        long long r = a % b;
        a = b;
        b = r;
    }
    return a;
}

/* The simplest form, with the bottom above 0. */
Fraction simplest(Fraction f)
{
    if (f.bottom < 0) {
        f.top = -f.top;
        f.bottom = -f.bottom;
    }
    long long g = gcd(f.top, f.bottom);
    if (g > 1) {
        f.top /= g;
        f.bottom /= g;
    }
    return f;
}

/* Write a fraction as text: "3/4", or just "2" when the bottom is 1. */
void fraction_text(Fraction f, char *out, int size)
{
    if (f.bottom == 1) {
        snprintf(out, size, "%lld", f.top);
    } else {
        snprintf(out, size, "%lld/%lld", f.top, f.bottom);
    }
}

/* ---------- the four operations ---------- */

/* Each one returns 1 and puts the answer in *r, or returns 0 if a number
 * gets too big. `steps` gets a line that shows the working (may be ""). */

int add(Fraction a, Fraction b, Fraction *r, char *steps, int size)
{
    long long g = gcd(a.bottom, b.bottom);
    long long lcm, top_a, top_b, top;
    if (!multiply_ok(a.bottom / g, b.bottom, &lcm)
        || !multiply_ok(a.top, lcm / a.bottom, &top_a)
        || !multiply_ok(b.top, lcm / b.bottom, &top_b) || !add_ok(top_a, top_b, &top)) {
        return 0;
    }
    if (a.bottom != b.bottom) {
        snprintf(steps, size, "%lld/%lld + %lld/%lld", top_a, lcm, top_b, lcm);
    } else {
        steps[0] = '\0';
    }
    r->top = top;
    r->bottom = lcm;
    *r = simplest(*r);
    return 1;
}

int subtract(Fraction a, Fraction b, Fraction *r, char *steps, int size)
{
    b.top = -b.top;
    if (!add(a, b, r, steps, size)) {
        return 0;
    }
    /* Show it as a subtraction again: "3/6 + -2/6" becomes "3/6 - 2/6". */
    char *plus = strstr(steps, " + -");
    if (plus != NULL) {
        memmove(plus + 3, plus + 4, strlen(plus + 4) + 1);
        plus[1] = '-';
    }
    return 1;
}

int multiply(Fraction a, Fraction b, Fraction *r, char *steps, int size)
{
    /* Cancel across first: a.top with b.bottom, and b.top with a.bottom. */
    long long g1 = gcd(a.top, b.bottom), g2 = gcd(b.top, a.bottom);
    if (g1 == 0) {
        g1 = 1;
    }
    if (g2 == 0) {
        g2 = 1;
    }
    Fraction x = {a.top / g1, a.bottom / g2}, y = {b.top / g2, b.bottom / g1};
    if (g1 > 1 || g2 > 1) {
        char tx[50], ty[50];
        fraction_text(x, tx, sizeof tx);
        fraction_text(y, ty, sizeof ty);
        snprintf(steps, size, "%s * %s", tx, ty);
    } else {
        steps[0] = '\0';
    }
    if (!multiply_ok(x.top, y.top, &r->top) || !multiply_ok(x.bottom, y.bottom, &r->bottom)) {
        return 0;
    }
    *r = simplest(*r);
    return 1;
}

/* Returns -1 for a division by zero. */
int divide(Fraction a, Fraction b, Fraction *r, char *steps, int size)
{
    if (b.top == 0) {
        return -1;
    }
    Fraction flipped = simplest((Fraction){b.bottom, b.top});
    char more[200], ta[50], tb[50];
    if (!multiply(a, flipped, r, more, sizeof more)) {
        return 0;
    }
    fraction_text(a, ta, sizeof ta);
    fraction_text(flipped, tb, sizeof tb);
    snprintf(steps, size, "%s * %s%s%s", ta, tb, more[0] ? " = " : "", more);
    return 1;
}

/* ---------- reading a fraction ---------- */

/* Read digits into *value (at most 10^15). Returns how many digits. */
int read_digits(const char **p, long long *value, int *too_big)
{
    int count = 0;
    *value = 0;
    while (isdigit((unsigned char)**p)) {
        if (*value > MAX_PART / 10) {
            *too_big = 1;
        } else {
            *value = *value * 10 + (**p - '0');
        }
        (*p)++;
        count++;
    }
    return count;
}

/* Read a fraction at *p: "3/4", "-2", "1 1/2" (a mixed number), "0.75"
 * or "-1.5". Returns 1 and moves *p past it, or 0 with the reason. */
int read_fraction(const char **p, Fraction *f, const char **problem)
{
    const char *s = *p;
    int too_big = 0, negative = 0;
    long long whole, top, bottom;

    s += strspn(s, " \t");
    if (*s == '-' || *s == '+') {
        negative = *s == '-';
        s++;
    }
    if (read_digits(&s, &whole, &too_big) == 0) {
        *problem = "expected a number such as 3/4, 2, 1 1/2 or 0.75";
        return 0;
    }
    if (*s == '.') {                               /* a decimal: 0.75 = 75/100 */
        s++;
        const char *start = s;
        bottom = 1;
        top = whole;
        while (isdigit((unsigned char)*s)) {
            if (s - start >= 15 || !multiply_ok(top, 10, &top) || !add_ok(top, *s - '0', &top)
                || top > MAX_PART * 10) {
                *problem = "use at most 15 digits after the point";
                return 0;
            }
            bottom *= 10;
            s++;
        }
        f->top = top;
        f->bottom = bottom;
    } else if (*s == '/') {                        /* 3/4, or 6/-8 */
        s++;
        int negative_bottom = *s == '-';
        if (negative_bottom) {
            s++;
        }
        if (read_digits(&s, &bottom, &too_big) == 0) {
            *problem = "expected the bottom number after /";
            return 0;
        }
        f->top = whole;
        f->bottom = negative_bottom ? -bottom : bottom;
    } else {
        /* A mixed number "1 1/2" has a space, digits and a / next. */
        const char *t = s + strspn(s, " \t");
        long long mixed_top, mixed_bottom;
        if (t != s && isdigit((unsigned char)*t)) {
            if (read_digits(&t, &mixed_top, &too_big) == 0 || *t != '/') {
                *problem = "a mixed number is written like 1 1/2";
                return 0;
            }
            t++;
            if (read_digits(&t, &mixed_bottom, &too_big) == 0 || mixed_bottom == 0) {
                *problem = "a mixed number is written like 1 1/2";
                return 0;
            }
            if (mixed_top >= mixed_bottom) {
                *problem = "in a mixed number like 1 1/2 the fraction must be less than 1";
                return 0;
            }
            /* 1 1/2 = (1 * 2 + 1) / 2; whole and mixed_bottom are at most 10^15 */
            if (!multiply_ok(whole, mixed_bottom, &f->top) || !add_ok(f->top, mixed_top, &f->top)) {
                too_big = 1;
            }
            f->bottom = mixed_bottom;
            s = t;
        } else {
            f->top = whole;
            f->bottom = 1;
        }
    }
    if (too_big) {
        *problem = "numbers can have up to 15 digits";
        return 0;
    }
    if (f->bottom == 0) {
        *problem = "the bottom of a fraction cannot be 0";
        return 0;
    }
    if (negative) {
        f->top = -f->top;
    }
    *f = simplest(*f);
    *p = s;
    return 1;
}

/* ---------- showing an answer ---------- */

void print_fraction(Fraction f)
{
    char text[50];
    fraction_text(f, text, sizeof text);
    printf("%s", text);
}

void print_mixed(Fraction f)
{
    long long whole = f.top / f.bottom;   /* C rounds towards 0: -7/2 gives -3 */
    long long rest = llabs(f.top % f.bottom);
    printf("  As a mixed number: %s%lld %lld/%lld\n", f.top < 0 && whole == 0 ? "-" : "",
           whole, rest, f.bottom);
}

/* One step of long division: the next digit of remainder / bottom is
 * (remainder * 10) / bottom. But remainder * 10 can be too big for a
 * long long, so the remainder is added 10 times instead, taking away the
 * bottom whenever the total reaches it. Nothing gets bigger than the
 * bottom. Returns the new remainder and puts the digit in *digit. */
long long times_ten(long long remainder, long long bottom, int *digit)
{
    long long total = 0;
    *digit = 0;
    for (int i = 0; i < 10; i++) {
        if (total >= bottom - remainder) {   /* total + remainder >= bottom */
            total -= bottom - remainder;
            (*digit)++;
        } else {
            total += remainder;
        }
    }
    return total;
}

/* Long division, with the repeating digits in ( ). */
void print_decimal(Fraction f)
{
    long long whole = llabs(f.top) / f.bottom;
    long long remainder = llabs(f.top) % f.bottom;
    printf("  As a decimal: %s%lld", f.top < 0 ? "-" : "", whole);
    if (remainder == 0) {
        printf("\n");
        return;
    }
    printf(".");

    if (f.bottom > MAX_REPEAT_BOTTOM) {
        /* Too big a bottom to remember every remainder: just show some. */
        for (int i = 0; i < 20 && remainder != 0; i++) {
            int d;
            remainder = times_ten(remainder, f.bottom, &d);
            printf("%d", d);
        }
        printf("%s\n", remainder != 0 ? "..." : "");
        return;
    }

    /* seen[r] is 1 + the place of the digit where remainder r was first
     * met, or 0 if it has not been met yet. */
    int *seen = calloc((size_t)f.bottom, sizeof *seen);
    char *digit = malloc((size_t)f.bottom + 1);
    if (seen == NULL || digit == NULL) {
        printf("(not enough memory)\n");
        free(seen);
        free(digit);
        return;
    }
    int count = 0;
    while (remainder != 0 && seen[remainder] == 0) {
        int d;
        seen[remainder] = count + 1;
        remainder = times_ten(remainder, f.bottom, &d);
        digit[count++] = (char)('0' + d);
    }
    int repeat_from = remainder == 0 ? count : seen[remainder] - 1;
    int period = count - repeat_from;
    if (count <= SHOWN_DIGITS) {
        for (int i = 0; i < count; i++) {
            printf("%s%c", i == repeat_from ? "(" : "", digit[i]);
        }
    } else {
        printf("%.*s...", SHOWN_DIGITS, digit);
    }
    if (period > 0 && count <= SHOWN_DIGITS) {
        printf(")\n  The digits in ( ) repeat for ever: %d of them.\n", period);
    } else if (period > 0) {
        printf("\n  From digit %d after the point, a block of %d digits repeats for ever.\n",
               repeat_from + 1, period);
    } else {
        printf("\n  The decimal ends: the bottom has no prime factors but 2 and 5.\n");
    }
    free(seen);
    free(digit);
}

/* The greedy way: take the biggest 1/n that is not more than what is
 * left, which is n = top / bottom rounded up, and go on with the rest. */
void print_egyptian(Fraction f)
{
    if (f.top <= 0 || f.top >= f.bottom) {
        return;   /* only for fractions between 0 and 1 */
    }
    if (f.top == 1) {
        printf("  It is already an Egyptian fraction (1 on top).\n");
        return;
    }
    printf("  As Egyptian fractions: ");
    Fraction left = f;
    for (int term = 0; term < EGYPTIAN_TERMS; term++) {
        long long n = (left.bottom + left.top - 1) / left.top;   /* rounded up */
        if (left.top == 1) {
            printf("1/%lld\n", left.bottom);
            return;
        }
        printf("1/%lld + ", n);
        char steps[200];
        if (!subtract(left, (Fraction){1, n}, &left, steps, sizeof steps)) {
            printf("...\n  (the next bottom is too big for a long long)\n");
            return;
        }
    }
    printf("...\n  (more than %d of them)\n", EGYPTIAN_TERMS);
}

/* ---------- input ---------- */

int read_line(const char *question, char *line, int size)
{
    printf("%s", question);
    if (fgets(line, size, stdin) == NULL) {
        printf("\n");
        return 0;
    }
    if (strchr(line, '\n') == NULL) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    line[strcspn(line, "\r\n")] = '\0';
    return 1;
}

/* Work out one line: a fraction, or two with + - * / between them. */
void work_out(const char *line)
{
    const char *p = line, *problem = "";
    Fraction a, b, r;
    if (!read_fraction(&p, &a, &problem)) {
        printf("  %s.\n", problem);
        return;
    }
    p += strspn(p, " \t");
    char op = *p;
    if (op == '\0') {
        printf("  = ");
        print_fraction(a);
        printf("\n");
        r = a;
    } else {
        if (strchr("+-*/x", op) == NULL) {
            printf("  Expected + - * or / after the first number.\n");
            return;
        }
        p++;
        if (!read_fraction(&p, &b, &problem)) {
            printf("  After %c: %s.\n", op, problem);
            return;
        }
        if (p[strspn(p, " \t")] != '\0') {
            printf("  Only two numbers, please, such as 1/2 + 1/3.\n");
            return;
        }
        char steps[300] = "";
        int ok;
        if (op == '+') {
            ok = add(a, b, &r, steps, sizeof steps);
        } else if (op == '-') {
            ok = subtract(a, b, &r, steps, sizeof steps);
        } else if (op == '/') {
            ok = divide(a, b, &r, steps, sizeof steps);
        } else {
            ok = multiply(a, b, &r, steps, sizeof steps);
            op = '*';
        }
        if (ok < 0) {
            printf("  Dividing by 0 has no answer.\n");
            return;
        }
        if (!ok) {
            printf("  The answer is too big for a long long (about 9.2 * 10^18).\n");
            return;
        }
        printf("  ");
        print_fraction(a);
        printf(" %c ", op);
        print_fraction(b);
        if (steps[0] != '\0') {
            printf(" = %s", steps);
        }
        printf(" = ");
        print_fraction(r);
        printf("\n");
    }
    if (r.bottom != 1 && llabs(r.top) > r.bottom) {
        print_mixed(r);
    }
    print_decimal(r);
    print_egyptian(r);
}

int main(void)
{
    char line[200];
    printf("Fractions, worked out exactly.\n");
    printf("Type a sum such as 1/6 + 3/10, 4/9 * 3/8, 2 1/2 / 0.25 or 1/7 - -1/7,\n");
    printf("or one number such as 5/6, 6/-8 or 0.375.\n");
    while (1) {
        if (!read_line("\n(Enter to stop) > ", line, sizeof line)) {
            break;
        }
        if (line[strspn(line, " \t")] == '\0') {
            break;
        }
        work_out(line);
    }
    printf("Bye!\n");
    return 0;
}
