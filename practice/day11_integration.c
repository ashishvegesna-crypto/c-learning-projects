/* Day 11: the area under a curve with three rules picked by function pointers
 *
 * The area under y = f(x) from x = a to x = b (the integral) can be
 * found by cutting it into n thin strips and adding up their areas. The
 * rules only differ in the shape they use for each strip:
 *
 *   midpoint:  a rectangle as tall as the curve in the middle of the strip
 *   trapezium: a straight line from the curve at one side to the other
 *   Simpson:   a parabola through both sides and the middle of two strips
 *
 * Each curve is a C function, and so is each rule. A rule gets the curve
 * as a FUNCTION POINTER, so one rule works for every curve, and the
 * program keeps the rules in a table of function pointers too, so one
 * loop tries all three.
 *
 * Most curves here have an exact answer from school calculus (the area
 * of x^2 from a to b is b^3/3 - a^3/3), worked out by another function
 * pointer, so the program can show how far off each rule is. Doubling n
 * makes the midpoint and trapezium errors about 4 times smaller, and
 * Simpson's about 16 times smaller. Simpson is even exact for x^3, but
 * not for x^4.
 *
 * 4 / (1 + x^2) has no exact answer without the maths library, except
 * that its area from 0 to 1 is exactly pi, so that one is checked too.
 * There Simpson's error even shrinks about 64 times for each doubling,
 * because the usual error terms at the two ends happen to cancel.
 *
 * Shows: function pointers as parameters, a typedef for them, a table
 *        of structs holding function pointers, and strtod for decimals.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit, strtod */
#include <string.h>   /* strchr, strcspn */
#include <ctype.h>    /* isspace */

#define PI 3.14159265358979323846

typedef double (*Func)(double x);
typedef double (*Rule)(Func f, double a, double b, int n);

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

/* Ask for a whole number between min and max. Enter gives the default. */
int ask_whole(const char *question, int min, int max, int default_value)
{
    char line[100];
    int value;
    char extra;

    while (1) {
        read_line(question, line, sizeof line);
        if (line[0] == '\0') {
            return default_value;
        }
        if (sscanf(line, "%d %c", &value, &extra) == 1 && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a whole number from %d to %d, or press Enter for %d.\n",
               min, max, default_value);
    }
}

/* Ask for a decimal number between min and max. Enter gives the default. */
double ask_number(const char *question, double min, double max, double default_value)
{
    char line[100];
    while (1) {
        read_line(question, line, sizeof line);
        if (line[0] == '\0') {
            return default_value;
        }
        char *end;
        double value = strtod(line, &end);
        while (isspace((unsigned char)*end)) {
            end++;
        }
        if (end != line && *end == '\0' && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a number from %g to %g, or press Enter for %g.\n",
               min, max, default_value);
    }
}

/* The curves, and an "antiderivative" for each that has one: the area
 * from a to b is F(b) - F(a). */
double square(double x)      { return x * x; }
double square_F(double x)    { return x * x * x / 3; }
double cubic(double x)       { return x * x * x - 2 * x + 1; }
double cubic_F(double x)     { return x * x * x * x / 4 - x * x + x; }
double fourth(double x)      { return x * x * x * x; }
double fourth_F(double x)    { return x * x * x * x * x / 5; }
double one_over(double x)    { return 1 / (x * x); }
double one_over_F(double x)  { return -1 / x; }
double pi_curve(double x)    { return 4 / (1 + x * x); }

typedef struct {
    const char *name;
    Func f;
    Func F;               /* NULL if there is no exact answer here */
    int needs_positive;   /* 1 if x = 0 or below is not allowed */
} Curve;

const Curve curves[] = {
    {"x^2", square, square_F, 0},
    {"x^3 - 2x + 1", cubic, cubic_F, 0},
    {"x^4", fourth, fourth_F, 0},
    {"1 / x^2 (x above 0 only)", one_over, one_over_F, 1},
    {"4 / (1 + x^2) (from 0 to 1 the area is pi)", pi_curve, NULL, 0},
};
#define CURVES ((int)(sizeof curves / sizeof curves[0]))

double midpoint(Func f, double a, double b, int n)
{
    double h = (b - a) / n;
    double sum = 0;
    for (int i = 0; i < n; i++) {
        sum += f(a + (i + 0.5) * h);
    }
    return sum * h;
}

double trapezium(Func f, double a, double b, int n)
{
    double h = (b - a) / n;
    double sum = (f(a) + f(b)) / 2;     /* the two ends count half */
    for (int i = 1; i < n; i++) {
        sum += f(a + i * h);
    }
    return sum * h;
}

/* n must be even: the strips are used two at a time. */
double simpson(Func f, double a, double b, int n)
{
    double h = (b - a) / n;
    double sum = f(a) + f(b);
    for (int i = 1; i < n; i++) {
        sum += f(a + i * h) * (i % 2 == 1 ? 4 : 2);   /* 1 4 2 4 2 ... 4 1 */
    }
    return sum * h / 3;
}

typedef struct {
    const char *name;
    Rule rule;
} Method;

const Method methods[] = {
    {"Midpoint", midpoint},
    {"Trapezium", trapezium},
    {"Simpson", simpson},
};
#define METHODS ((int)(sizeof methods / sizeof methods[0]))

double size_of(double x)
{
    return x < 0 ? -x : x;
}

/* The exact area, or sets *known to 0 if there is none. */
double exact_area(const Curve *c, double a, double b, int *known)
{
    *known = 1;
    if (c->F != NULL) {
        return c->F(b) - c->F(a);
    }
    if (c->f == pi_curve && a == 0 && b == 1) {
        return PI;
    }
    *known = 0;
    return 0;
}

void work_out(const Curve *c, double a, double b, int n)
{
    int known;
    double exact = exact_area(c, a, b, &known);

    printf("\nArea under %s from %g to %g with %d strips:\n\n", c->name, a, b, n);
    printf("  %-10s %20s %14s\n", "Rule", "Area", known ? "Error" : "");
    for (int m = 0; m < METHODS; m++) {
        double area = methods[m].rule(c->f, a, b, n);
        printf("  %-10s %20.12f", methods[m].name, area);
        if (known) {
            printf(" %14.2e", area - exact);
        }
        printf("\n");
    }
    if (known) {
        printf("  %-10s %20.12f\n", "Exact", exact);
    } else {
        printf("  (No exact answer for this curve here, except from 0 to 1.)\n");
        return;
    }

    /* How the error shrinks when the strips are doubled. */
    printf("\nSize of the error as the strips are doubled (and how many times smaller):\n\n");
    printf("  %6s", "Strips");
    for (int m = 0; m < METHODS; m++) {
        printf("  %-18s", methods[m].name);
    }
    printf("\n");
    double last[METHODS] = {0};
    for (int strips = 2; strips <= 1024; strips *= 2) {
        printf("  %6d", strips);
        for (int m = 0; m < METHODS; m++) {
            double error = size_of(methods[m].rule(c->f, a, b, strips) - exact);
            printf("  %9.2e", error);
            /* Below about 1e-12 the error is only rounding, not the rule. */
            if (strips > 2 && error > 1e-12 && last[m] > 1e-12) {
                printf(" (x%4.1f)", last[m] / error);
            } else {
                printf("        ");
            }
            last[m] = error;
        }
        printf("\n");
    }
    printf("  (An error of 0.00e+00 or under about 1e-12 means the rule is exact,\n"
           "  and what is left is only the rounding of double numbers.)\n");
}

int main(void)
{
    char line[20];
    printf("Area under a curve with the midpoint, trapezium and Simpson rules.\n");
    while (1) {
        printf("\n");
        for (int i = 0; i < CURVES; i++) {
            printf("  %d %s\n", i + 1, curves[i].name);
        }
        const Curve *c = &curves[ask_whole("Curve (Enter for 1): ", 1, CURVES, 1) - 1];

        double a, b;
        while (1) {
            double low = c->needs_positive ? 0.001 : -100;
            a = ask_number("From x = (Enter for 1): ", low, 100, 1);
            b = ask_number("To x = (Enter for 2): ", low, 100, 2);
            if (b > a) {
                break;
            }
            printf("  The end must be bigger than the start.\n");
        }
        if (c->f == pi_curve) {
            printf("  (Try from 0 to 1 to get pi.)\n");
        }

        int n = ask_whole("Number of strips, even (Enter for 8): ", 2, 100000, 8);
        if (n % 2 == 1) {
            n++;
            printf("  Simpson needs an even number, so %d strips are used.\n", n);
        }
        work_out(c, a, b, n);

        read_line("\nAnother curve? Type 1 for yes (Enter means no): ", line, sizeof line);
        if (strcmp(line, "1") != 0) {
            break;
        }
    }
    printf("Bye!\n");
    return 0;
}
