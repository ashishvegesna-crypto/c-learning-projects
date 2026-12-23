/* Day 12: where a curve crosses zero, by bisection, Newton and the secant
 *
 * Many equations have no formula for their answer, such as
 * x^3 - 2x - 5 = 0. But we can find where the curve y = f(x) crosses the
 * x-axis step by step, getting closer each time:
 *
 *   bisection: start with a and b where f has opposite signs, so the
 *              curve crosses zero between them. Look at the middle and
 *              keep the half where the sign still changes. Every step
 *              halves the gap, so it is slow but it never fails.
 *   Newton:    from a guess x, follow the tangent (the straight line
 *              with the curve's slope f'(x)) down to the x-axis:
 *              x = x - f(x) / f'(x). Near the answer the number of right
 *              digits about doubles at every step, but it needs the
 *              slope, and it can fail: on a flat spot (f'(x) = 0) the
 *              tangent never meets the axis, and from a bad start it can
 *              even jump between two points for ever.
 *   secant:    like Newton, but with the line through the last two
 *              points instead of the tangent, so no slope is needed. It
 *              is nearly as fast, but it needs a good start too: for a
 *              cube root of a big N, with one end at 0 where x^3 is
 *              flat, it creeps along and gives up after 100 steps.
 *
 * For x^2 - N, Newton's step becomes x = (x + N / x) / 2: the average of
 * x and N / x. That is how square roots were found by hand 2000 years
 * ago (Heron's method).
 *
 * Each curve is a C function, and so is its slope. They sit in a table
 * of structs with function pointers, and the three methods sit in a
 * table of function pointers too, so one loop runs them all and their
 * steps are printed side by side.
 *
 * Shows: function pointers in a struct and in an array, a typedef for
 *        them, an enum for how a method ended, and the stopping rules a
 *        loop needs when it works with decimals.
 */

#include <stdio.h>
#include <stdlib.h>   /* strtod */
#include <string.h>   /* strchr, strcspn */
#include <math.h>     /* fabs, isfinite */

#define MAX_STEPS 100
#define TOLERANCE 1e-12   /* stop when a step moves x less than this part of x */

typedef double (*Func)(double x);

double n_value = 10;   /* the N in x^2 - N and x^3 - N */

double f1(double x) { return x * x - 2; }
double d1(double x) { return 2 * x; }
double f2(double x) { return x * x * x - 2 * x - 5; }
double d2(double x) { return 3 * x * x - 2; }
double f3(double x) { return x * x * x - 3 * x + 1; }
double d3(double x) { return 3 * x * x - 3; }
double f4(double x) { return x * x * x - 2 * x + 2; }
double d4(double x) { return 3 * x * x - 2; }
double f5(double x) { return x * x - n_value; }
double d5(double x) { return 2 * x; }
double f6(double x) { return x * x * x - n_value; }
double d6(double x) { return 3 * x * x; }

typedef struct {
    const char *name;
    Func f;
    Func slope;          /* f'(x), for Newton */
    double a, b;         /* where to look, unless another place is typed */
    const char *note;
} Curve;

#define CURVES 6
Curve curve[CURVES] = {
    {"x^2 - 2", f1, d1, 0, 2, "the square root of 2"},
    {"x^3 - 2x - 5", f2, d2, 2, 3, "the equation Newton himself tried his method on"},
    {"x^3 - 3x + 1", f3, d3, 0, 1, "it crosses zero 3 times; Newton from 1 meets a flat spot"},
    {"x^3 - 2x + 2", f4, d4, -2, 0, "Newton from 0 jumps between 0 and 1 for ever"},
    {"x^2 - N", f5, d5, 0, 0, "the square root of a number you type"},
    {"x^3 - N", f6, d6, 0, 0, "the cube root of a number you type"},
};

typedef enum { FOUND, NO_SIGN_CHANGE, FLAT, RAN_AWAY, LOOP, TOO_MANY_STEPS } Result;

/* Every method gets the curve and the two ends, writes each new x into
 * x[] and puts the number of steps in *steps. Newton starts from b. */
typedef Result (*Method)(const Curve *c, double a, double b, double x[], int *steps);

int same_sign(double p, double q)
{
    return (p > 0 && q > 0) || (p < 0 && q < 0);
}

/* Is the step from x to next too small to matter? Close to 0 that means
 * less than TOLERANCE, and for big numbers less than TOLERANCE times x,
 * because a double only keeps about 16 digits however big x is. */
int settled(double x, double next)
{
    double size = fabs(next) > 1 ? fabs(next) : 1;
    return fabs(next - x) < TOLERANCE * size;
}

Result bisection(const Curve *c, double a, double b, double x[], int *steps)
{
    double fa = c->f(a), fb = c->f(b);
    *steps = 0;
    if (fa == 0 || fb == 0) {
        x[(*steps)++] = fa == 0 ? a : b;
        return FOUND;
    }
    if (same_sign(fa, fb)) {
        return NO_SIGN_CHANGE;
    }
    while (*steps < MAX_STEPS) {
        double middle = (a + b) / 2;
        double fm = c->f(middle);
        x[(*steps)++] = middle;
        if (fm == 0 || settled(a, b)) {
            return FOUND;
        }
        if (same_sign(fm, fa)) {
            a = middle;         /* the crossing is in the right half */
            fa = fm;
        } else {
            b = middle;         /* the crossing is in the left half */
        }
    }
    return TOO_MANY_STEPS;
}

Result newton(const Curve *c, double a, double b, double x[], int *steps)
{
    (void)a;   /* Newton needs only one starting point */
    double now = b;
    *steps = 0;
    while (*steps < MAX_STEPS) {
        double slope = c->slope(now);
        if (slope == 0) {
            return FLAT;
        }
        double next = now - c->f(now) / slope;
        if (!isfinite(next) || fabs(next) > 1e15) {
            return RAN_AWAY;
        }
        if (*steps >= 2 && next == x[*steps - 2]) {
            x[(*steps)++] = next;
            return LOOP;   /* back where it was two steps ago */
        }
        x[(*steps)++] = next;
        if (settled(now, next) || c->f(next) == 0) {
            return FOUND;
        }
        now = next;
    }
    return TOO_MANY_STEPS;
}

Result secant(const Curve *c, double a, double b, double x[], int *steps)
{
    double x0 = a, x1 = b, f0 = c->f(a), f1 = c->f(b);
    *steps = 0;
    while (*steps < MAX_STEPS) {
        if (f1 == f0) {
            return FLAT;   /* the line through the two points is flat */
        }
        double next = x1 - f1 * (x1 - x0) / (f1 - f0);
        if (!isfinite(next) || fabs(next) > 1e15) {
            return RAN_AWAY;
        }
        x[(*steps)++] = next;
        if (settled(x1, next) || c->f(next) == 0) {
            return FOUND;
        }
        x0 = x1;
        f0 = f1;
        x1 = next;
        f1 = c->f(next);
    }
    return TOO_MANY_STEPS;
}

#define METHODS 3
Method method[METHODS] = {bisection, newton, secant};
const char *METHOD_NAME[METHODS] = {"bisection", "Newton", "secant"};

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

/* Is the whole line empty or only spaces? */
int is_blank(const char *s)
{
    return s[strspn(s, " \t")] == '\0';
}

/* Read up to `wanted` decimals from a line. Returns how many were read,
 * or -1 if something else is in the line. */
int read_decimals(const char *line, double value[], int wanted)
{
    int count = 0;
    const char *p = line;
    while (1) {
        p += strspn(p, " \t,");
        if (*p == '\0') {
            return count;
        }
        char *end;
        double v = strtod(p, &end);
        if (end == p || count == wanted || !isfinite(v) || fabs(v) > 1e12) {
            return -1;
        }
        value[count++] = v;
        p = end;
    }
}

/* Ask for a whole number from min to max, with Enter for the default.
 * Returns -1 when the input has ended. */
int ask_whole(const char *question, int min, int max, int default_value)
{
    char line[100];
    while (1) {
        if (!read_line(question, line, sizeof line)) {
            return -1;
        }
        if (is_blank(line)) {
            return default_value;
        }
        char *end;
        long v = strtol(line, &end, 10);
        if (end != line && end[strspn(end, " \t")] == '\0' && v >= min && v <= max) {
            return (int)v;
        }
        printf("  Please type a whole number from %d to %d, or press Enter for %d.\n", min, max,
               default_value);
    }
}

/* ---------- showing the steps ---------- */

void print_x(double v)
{
    if (fabs(v) < 1e5) {
        printf("  %17.12f", v);
    } else {
        printf("  %17.6e", v);
    }
}

void run_all(const Curve *c, double a, double b)
{
    static double x[METHODS][MAX_STEPS];
    int steps[METHODS], most = 0;
    Result result[METHODS];

    for (int m = 0; m < METHODS; m++) {
        result[m] = method[m](c, a, b, x[m], &steps[m]);
        if (steps[m] > most) {
            most = steps[m];
        }
    }

    printf("\n  y = %s, looking between %g and %g (Newton starts at %g):\n\n", c->name, a, b, b);
    printf("  step");
    for (int m = 0; m < METHODS; m++) {
        printf("  %17s", METHOD_NAME[m]);
    }
    printf("\n");
    for (int s = 0; s < most; s++) {
        printf("  %4d", s + 1);
        for (int m = 0; m < METHODS; m++) {
            if (s < steps[m]) {
                print_x(x[m][s]);
            } else {
                printf("  %17s", "");
            }
        }
        printf("\n");
    }

    printf("\n");
    for (int m = 0; m < METHODS; m++) {
        printf("  %-9s ", METHOD_NAME[m]);
        double last = steps[m] > 0 ? x[m][steps[m] - 1] : b;
        switch (result[m]) {
        case FOUND:
            printf("x = %.12g after %d step%s, where f(x) = %.2g\n", last, steps[m],
                   steps[m] == 1 ? "" : "s", c->f(last));
            break;
        case NO_SIGN_CHANGE:
            printf("cannot start: f(%g) and f(%g) have the same sign, so a crossing\n"
                   "            between them is not sure\n", a, b);
            break;
        case FLAT:
            printf("stopped at x = %g: the line it follows is flat there and never\n"
                   "            meets the x-axis\n", last);
            break;
        case RAN_AWAY:
            printf("stopped: x ran away towards infinity\n");
            break;
        case LOOP:
            printf("stopped: x is back at %g, where it was two steps ago, so it would\n"
                   "            jump between %g and %g for ever\n", last, last, x[m][steps[m] - 2]);
            break;
        default:
            printf("gave up after %d steps without settling down\n", MAX_STEPS);
            break;
        }
    }
}

int main(void)
{
    char line[200];
    printf("Where does a curve cross zero? Three ways of getting closer step by step.\n");
    while (1) {
        printf("\n");
        for (int i = 0; i < CURVES; i++) {
            printf("  %d. y = %-14s %s\n", i + 1, curve[i].name, curve[i].note);
        }
        int choice = ask_whole("Which curve (1 to 6, Enter for 1)? ", 1, CURVES, 1);
        if (choice < 0) {
            break;
        }
        Curve *c = &curve[choice - 1];

        if (c->f == f5 || c->f == f6) {
            int square = c->f == f5;
            while (1) {
                double v[1];
                if (!read_line(square ? "N, from 0 to 1000000 (Enter for 10): "
                                      : "N, from -1000000 to 1000000 (Enter for 10): ",
                               line, sizeof line)) {
                    printf("Bye!\n");
                    return 0;
                }
                int count = read_decimals(line, v, 1);
                if (count == 0) {
                    v[0] = 10;
                }
                if (count >= 0 && fabs(v[0]) <= 1e6 && (!square || v[0] >= 0)) {
                    n_value = v[0];
                    break;
                }
                printf("  Please type %s up to 1000000, such as 10 or 2.25.\n",
                       square ? "a number from 0" : "one number from -1000000");
            }
            /* Where to look: the square root of N is never more than
             * 1 + N/2, and the cube root never more than 1 + N/3. For a
             * negative N the range ends below 0, because x^3 is flat at 0
             * and Newton starts at the end of the range. */
            double size = fabs(n_value);
            if (square) {
                c->a = 0;
                c->b = 1 + size / 2;
            } else if (n_value >= 0) {
                c->a = 0;
                c->b = 1 + size / 3;
            } else {
                c->a = -(1 + size / 3);
                c->b = size < 1 ? -size : -1;
            }
        }

        double a = c->a, b = c->b;
        while (1) {
            double v[2];
            char question[100];
            snprintf(question, sizeof question, "Look between which two numbers (Enter for %g %g)? ", a, b);
            if (!read_line(question, line, sizeof line)) {
                printf("Bye!\n");
                return 0;
            }
            int count = read_decimals(line, v, 2);
            if (count == 0) {
                break;
            }
            if (count == 2 && v[0] < v[1]) {
                a = v[0];
                b = v[1];
                break;
            }
            printf("  Please type two numbers with the smaller first, such as -1 2.\n");
        }

        run_all(c, a, b);
        if (ask_whole("\nTry again? 1 for yes (Enter means no): ", 0, 1, 0) != 1) {
            break;
        }
    }
    printf("Bye!\n");
    return 0;
}
