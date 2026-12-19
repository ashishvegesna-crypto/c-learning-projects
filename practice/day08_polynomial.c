/* Day 8: add and multiply polynomials stored in linked lists
 *
 * A polynomial such as 3x^2 + 2x - 5 is a list of terms, and each term is
 * a coefficient (3) and a power (2). Here every term is one node of a
 * linked list, kept in order from the highest power to the lowest:
 *
 *   [3, 2] -> [2, 1] -> [-5, 0] -> NULL
 *
 * Only the terms that are really there take a node, so x^40 + 1 needs two
 * nodes, not 41 places in an array.
 *
 * add_term() is the heart of the program. It walks the list to the right
 * place and either puts a new node there, or adds to a term that already
 * has that power (and removes the node if the coefficient becomes 0).
 * Adding and multiplying are then only loops that call add_term().
 *
 * Type polynomials like  3x^2 + 2x - 5   or   x^3 - x   or   -4.
 * Whole-number coefficients only, from -1000000 to 1000000, powers from
 * 0 to 50. Spaces are optional, and X works as well as x.
 *
 * Shows: a linked list kept in order, a pointer to a pointer to change the
 *        list (Term **), malloc and free, reading text one character at a
 *        time, and Horner's rule to work out the value.
 */

#include <stdio.h>
#include <stdlib.h>   /* malloc, free, exit, llabs */
#include <string.h>   /* strchr, strcspn */
#include <ctype.h>    /* isdigit, isspace */

#define MAX_COEFF 1000000
#define MAX_POWER 50
#define LIMIT 1000000000000000LL   /* 10^15: bigger values are refused */

typedef struct Term {
    long long coeff;
    int power;
    struct Term *next;
} Term;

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

/* Add coeff * x^power to the list, keeping it in order of power.
 * list is a pointer to the head pointer, so the head can change. */
void add_term(Term **list, long long coeff, int power)
{
    if (coeff == 0) {
        return;
    }
    Term **place = list;
    while (*place != NULL && (*place)->power > power) {
        place = &(*place)->next;           /* move to the next node's "next" */
    }

    if (*place != NULL && (*place)->power == power) {
        (*place)->coeff += coeff;          /* same power: add the coefficients */
        if ((*place)->coeff == 0) {
            Term *gone = *place;
            *place = gone->next;           /* unlink it, then free it */
            free(gone);
        }
        return;
    }

    Term *node = malloc(sizeof *node);
    if (node == NULL) {
        printf("Out of memory.\n");
        exit(1);
    }
    node->coeff = coeff;
    node->power = power;
    node->next = *place;                   /* link it in before the smaller power */
    *place = node;
}

void free_list(Term *list)
{
    while (list != NULL) {
        Term *next = list->next;
        free(list);
        list = next;
    }
}

/* Print like 3x^2 + 2x - 5. An empty list is the polynomial 0. */
void print_poly(const Term *list)
{
    if (list == NULL) {
        printf("0");
        return;
    }
    for (const Term *t = list; t != NULL; t = t->next) {
        long long size = llabs(t->coeff);
        if (t == list) {
            if (t->coeff < 0) {
                printf("-");
            }
        } else {
            printf(t->coeff < 0 ? " - " : " + ");
        }
        if (size != 1 || t->power == 0) {
            printf("%lld", size);          /* 1x is written as x */
        }
        if (t->power >= 1) {
            printf("x");
        }
        if (t->power >= 2) {
            printf("^%d", t->power);
        }
    }
}

/* Read a whole number at text[*i]. Returns 0 if there are no digits or
 * it is bigger than max. */
int read_number(const char *text, int *i, long long max, long long *value)
{
    if (!isdigit((unsigned char)text[*i])) {
        return 0;
    }
    *value = 0;
    while (isdigit((unsigned char)text[*i])) {
        *value = *value * 10 + (text[*i] - '0');
        if (*value > max) {
            return 0;
        }
        (*i)++;
    }
    return 1;
}

void skip_spaces(const char *text, int *i)
{
    while (isspace((unsigned char)text[*i])) {
        (*i)++;
    }
}

/* Turn text such as "3x^2 + 2x - 5" into a list. Returns 1 on success,
 * or 0 after printing what is wrong (and *list is then NULL). */
int parse_poly(const char *text, Term **list)
{
    int i = 0;
    int first = 1;
    int ok = 1;
    *list = NULL;

    skip_spaces(text, &i);
    if (text[i] == '\0') {
        printf("  Please type a polynomial.\n");
        return 0;
    }
    while (text[i] != '\0') {
        int sign = 1;
        if (text[i] == '+' || text[i] == '-') {
            sign = (text[i] == '-') ? -1 : 1;
            i++;
            skip_spaces(text, &i);
        } else if (!first) {
            printf("  Expected + or - before \"%s\".\n", text + i);
            ok = 0;
            break;
        }

        long long coeff = 1;               /* "x" means 1x */
        long long power = 0;
        int has_number = 0;
        if (isdigit((unsigned char)text[i])) {
            if (!read_number(text, &i, MAX_COEFF, &coeff)) {
                printf("  Coefficients go from -%d to %d.\n", MAX_COEFF, MAX_COEFF);
                ok = 0;
                break;
            }
            has_number = 1;
            skip_spaces(text, &i);
        }
        if (text[i] == 'x' || text[i] == 'X') {
            i++;
            power = 1;
            skip_spaces(text, &i);
            if (text[i] == '^') {
                i++;
                skip_spaces(text, &i);
                if (!read_number(text, &i, MAX_POWER, &power)) {
                    printf("  After ^ type a power from 0 to %d.\n", MAX_POWER);
                    ok = 0;
                    break;
                }
                skip_spaces(text, &i);
            }
        } else if (!has_number) {
            if (text[i] == '\0') {
                printf("  The polynomial ends with a sign and no term.\n");
            } else {
                printf("  Expected a number or x at \"%s\".\n", text + i);
            }
            ok = 0;
            break;
        }
        add_term(list, sign * coeff, (int)power);
        first = 0;
    }

    if (!ok) {
        free_list(*list);
        *list = NULL;
        return 0;
    }
    return 1;
}

/* A new list with every term of a and of b. a and b are not changed. */
Term *add_polys(const Term *a, const Term *b)
{
    Term *sum = NULL;
    for (const Term *t = a; t != NULL; t = t->next) {
        add_term(&sum, t->coeff, t->power);
    }
    for (const Term *t = b; t != NULL; t = t->next) {
        add_term(&sum, t->coeff, t->power);
    }
    return sum;
}

/* Every term of a times every term of b: multiply the coefficients and
 * add the powers, then add_term() collects the same powers together. */
Term *multiply_polys(const Term *a, const Term *b)
{
    Term *product = NULL;
    for (const Term *s = a; s != NULL; s = s->next) {
        for (const Term *t = b; t != NULL; t = t->next) {
            add_term(&product, s->coeff * t->coeff, s->power + t->power);
        }
    }
    return product;
}

/* The derivative: c x^p becomes c*p x^(p-1), and a number becomes 0. */
Term *derivative(const Term *a)
{
    Term *result = NULL;
    for (const Term *t = a; t != NULL; t = t->next) {
        if (t->power > 0) {
            add_term(&result, t->coeff * t->power, t->power - 1);
        }
    }
    return result;
}

/* Value at x with Horner's rule: 3x^2 + 2x - 5 = (3x + 2)x - 5, so we
 * only multiply by x again and again. A missing power counts as a 0
 * coefficient. Returns 0 if the value would go past 10^15. */
int value_at(const Term *list, long long x, long long *result)
{
    long long r = 0;
    int power = (list == NULL) ? 0 : list->power;
    const Term *t = list;
    for (int p = power; p >= 0; p--) {
        if (r != 0 && llabs(x) > LIMIT / llabs(r)) {
            return 0;
        }
        r = r * x;
        if (t != NULL && t->power == p) {
            r += t->coeff;
            t = t->next;
        }
        if (llabs(r) > LIMIT) {
            return 0;
        }
    }
    *result = r;
    return 1;
}

void show(const char *label, const Term *list)
{
    printf("  %-12s", label);
    print_poly(list);
    printf("\n");
}

/* Ask until the text is a valid polynomial. */
Term *ask_poly(const char *question)
{
    char line[200];
    Term *list;
    while (1) {
        read_line(question, line, sizeof line);
        if (parse_poly(line, &list)) {
            return list;
        }
    }
}

int main(void)
{
    printf("Polynomials in linked lists\n");
    printf("Type them like 3x^2 + 2x - 5 (powers 0 to %d).\n\n", MAX_POWER);

    while (1) {
        Term *p = ask_poly("First polynomial P:  ");
        Term *q = ask_poly("Second polynomial Q: ");

        Term *sum = add_polys(p, q);
        Term *product = multiply_polys(p, q);
        Term *dp = derivative(p);

        printf("\n");
        show("P", p);
        show("Q", q);
        show("P + Q", sum);
        show("P x Q", product);
        show("P' (slope)", dp);

        char line[50];
        long long x;
        char extra;
        while (1) {
            read_line("\nWork out P, Q and P x Q at x = (Enter to skip): ", line, sizeof line);
            if (line[0] == '\0') {
                break;
            }
            if (sscanf(line, "%lld %c", &x, &extra) != 1 || x < -1000 || x > 1000) {
                printf("  Please type a whole number from -1000 to 1000.\n");
                continue;
            }
            const Term *lists[] = {p, q, product};
            const char *names[] = {"P", "Q", "P x Q"};
            long long values[3];
            int all_found = 1;
            for (int k = 0; k < 3; k++) {
                if (value_at(lists[k], x, &values[k])) {
                    printf("  %-6s at x = %lld is %lld\n", names[k], x, values[k]);
                } else {
                    printf("  %-6s at x = %lld is too big to show\n", names[k], x);
                    all_found = 0;
                }
            }
            /* Check: multiplying the two values must give the value of P x Q. */
            if (all_found && (values[1] == 0 || llabs(values[0]) <= LIMIT / llabs(values[1]))) {
                printf("  Check: %lld x %lld = %lld, %s\n", values[0], values[1],
                       values[0] * values[1],
                       values[0] * values[1] == values[2] ? "the same as P x Q" : "NOT the same!");
            }
            break;
        }

        free_list(p);
        free_list(q);
        free_list(sum);
        free_list(product);
        free_list(dp);

        read_line("\nAgain? Type 1 for yes (Enter means no): ", line, sizeof line);
        if (strcmp(line, "1") != 0) {
            break;
        }
        printf("\n");
    }
    printf("Bye!\n");
    return 0;
}
