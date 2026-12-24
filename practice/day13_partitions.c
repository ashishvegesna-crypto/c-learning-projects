/* Day 13: partitions of a number
 *
 * A partition of n is a way to write n as a sum of whole numbers from
 * 1 up, where the order does not matter. 5 has 7 partitions:
 *
 *     5   4+1   3+2   3+1+1   2+2+1   2+1+1+1   1+1+1+1+1
 *
 * Listing them (choice 1) is recursion: to split what is left, choose
 * the first part (no bigger than the part before it, so each partition
 * comes out once, biggest parts first), then split the rest the same
 * way. Each partition can also be drawn as rows of dots, one row for
 * each part (a Ferrers diagram).
 *
 * Counting them (choice 2) would take far too long by listing, as the
 * numbers grow very fast (p(100) is 190569292), so a table is used, the
 * same idea as counting the ways to pay in day11_coin_change.c with
 * coins 1, 2, 3 ... n:
 *
 *     ways[i] = partitions of i using only the parts tried so far
 *     adding part k: ways[i] += ways[i - k], for i going up from k
 *
 * Going up lets part k be used many times. Going DOWN would use each
 * part at most once, which counts the partitions into DIFFERENT parts.
 *
 * Choice 3 shows a surprise found by Euler: the partitions of n into
 * different parts are always as many as the partitions into odd parts.
 * For 5: 5, 4+1, 3+2 and 5, 3+1+1, 1+1+1+1+1, three of each.
 *
 * Shows: recursion with an array that is filled and unfilled as it goes
 *        (backtracking), dynamic programming with a 1D table, unsigned
 *        long long and its limit, and checking one method against
 *        another.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn, strcmp */
#include <limits.h>   /* ULLONG_MAX */

#define MAX_LIST 20       /* 627 partitions */
#define MAX_COUNT 400     /* p(400) still fits in unsigned long long */

enum { ANY_PARTS, DIFFERENT_PARTS, ODD_PARTS };

static int parts[MAX_COUNT + 1];
static int listed;

void print_partition(int len, int dots)
{
    printf("  %4d.  ", listed);
    for (int i = 0; i < len; i++) {
        printf("%s%d", i > 0 ? "+" : "", parts[i]);
    }
    printf("\n");
    if (dots) {
        for (int i = 0; i < len; i++) {
            printf("         ");
            for (int k = 0; k < parts[i]; k++) {
                printf("o ");
            }
            printf("\n");
        }
        printf("\n");
    }
}

/* Split left into parts no bigger than biggest, after len parts so far.
 * kind says which parts may be used. */
void list_partitions(int left, int biggest, int len, int kind, int print, int dots)
{
    if (left == 0) {
        listed++;
        if (print) {
            print_partition(len, dots);
        }
        return;
    }
    if (biggest > left) {
        biggest = left;
    }
    for (int first = biggest; first >= 1; first--) {
        if (kind == ODD_PARTS && first % 2 == 0) {
            continue;
        }
        parts[len] = first;
        /* different parts: the next one must be smaller */
        int next_biggest = kind == DIFFERENT_PARTS ? first - 1 : first;
        list_partitions(left - first, next_biggest, len + 1, kind, print, dots);
    }
}

/* Counts the partitions of every number up to n with a table. */
void count_table(int n, int kind, unsigned long long ways[])
{
    for (int i = 0; i <= n; i++) {
        ways[i] = 0;
    }
    ways[0] = 1;      /* one way to make 0: no parts at all */
    for (int k = 1; k <= n; k++) {
        if (kind == ODD_PARTS && k % 2 == 0) {
            continue;
        }
        if (kind == DIFFERENT_PARTS) {
            for (int i = n; i >= k; i--) {   /* down: part k at most once */
                ways[i] += ways[i - k];
            }
        } else {
            for (int i = k; i <= n; i++) {   /* up: part k any number of times */
                ways[i] += ways[i - k];
            }
        }
    }
}

/* ---------- input ---------- */

void read_line(const char *question, char *line, int size)
{
    printf("%s", question);
    if (fgets(line, size, stdin) == NULL) {
        printf("\nNo input. Stopping.\n");
        exit(0);
    }
    if (strchr(line, '\n') == NULL) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    line[strcspn(line, "\r\n")] = '\0';
}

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

int ask_yes(const char *question)
{
    char line[100];
    while (1) {
        read_line(question, line, sizeof line);
        if (line[0] == '\0' || strcmp(line, "n") == 0 || strcmp(line, "N") == 0) {
            return 0;
        }
        if (strcmp(line, "y") == 0 || strcmp(line, "Y") == 0) {
            return 1;
        }
        printf("  Please type y or n (Enter means n).\n");
    }
}

/* ---------- the choices ---------- */

void list_choice(void)
{
    int n = ask_whole("\nNumber to split (1 to 20, Enter for 5): ", 1, MAX_LIST, 5);
    int dots = n <= 6 && ask_yes("Draw each one as rows of dots? (y/n, Enter for n): ");
    printf("\n");
    listed = 0;
    list_partitions(n, n, 0, ANY_PARTS, 1, dots);

    unsigned long long ways[MAX_LIST + 1];
    count_table(n, ANY_PARTS, ways);
    printf("\n  %d partition%s of %d listed; the table says p(%d) = %llu: %s\n",
           listed, listed == 1 ? "" : "s", n, n, ways[n],
           (unsigned long long)listed == ways[n] ? "they agree." : "they DO NOT agree.");
}

void count_choice(void)
{
    int n = ask_whole("\nCount the partitions up to (1 to 400, Enter for 100): ", 1, MAX_COUNT, 100);
    static unsigned long long ways[MAX_COUNT + 1];
    count_table(n, ANY_PARTS, ways);

    printf("\n     n                  p(n)\n");
    for (int i = 1; i <= n; i++) {
        /* every number up to 10, then every 10th, then the last */
        if (i <= 10 || i % 10 == 0 || i == n) {
            printf("  %4d  %20llu\n", i, ways[i]);
        }
    }

    /* check the first 20 against listing them one by one */
    int checked = n < MAX_LIST ? n : MAX_LIST;
    int agree = 0;
    for (int i = 1; i <= checked; i++) {
        listed = 0;
        list_partitions(i, i, 0, ANY_PARTS, 0, 0);
        agree += (unsigned long long)listed == ways[i];
    }
    printf("\n  Check: for 1 to %d the table and the listing agree %d time%s out of %d.\n",
           checked, agree, agree == 1 ? "" : "s", checked);
    if (n >= 100) {
        printf("  Check: p(100) = %llu, and the known value is 190569292.\n", ways[100]);
    }
    if (n == MAX_COUNT) {
        printf("  p(400) is not far from the limit of unsigned long long (%llu),\n", ULLONG_MAX);
        printf("  which is why the program stops there.\n");
    }
}

void euler_choice(void)
{
    int n = ask_whole("\nNumber (1 to 20, Enter for 7): ", 1, MAX_LIST, 7);

    printf("\n  Partitions of %d into different parts:\n", n);
    listed = 0;
    list_partitions(n, n, 0, DIFFERENT_PARTS, 1, 0);
    int different = listed;

    printf("\n  Partitions of %d into odd parts:\n", n);
    listed = 0;
    list_partitions(n, n, 0, ODD_PARTS, 1, 0);
    int odd = listed;

    printf("\n  %d into different parts and %d into odd parts: %s\n", different, odd,
           different == odd ? "the same, as Euler showed." : "NOT the same!");

    /* and with the tables for every number up to 400 */
    static unsigned long long d[MAX_COUNT + 1], o[MAX_COUNT + 1];
    count_table(MAX_COUNT, DIFFERENT_PARTS, d);
    count_table(MAX_COUNT, ODD_PARTS, o);
    int same = 0;
    for (int i = 1; i <= MAX_COUNT; i++) {
        same += d[i] == o[i];
    }
    printf("  With the tables, the two counts are equal for %d of the numbers 1 to %d\n",
           same, MAX_COUNT);
    printf("  (for 100 both are %llu).\n", d[100]);
}

int main(void)
{
    char line[100];
    printf("Partitions of a number\n");
    while (1) {
        printf("\n1. List the partitions of a number\n");
        printf("2. Count the partitions with a table\n");
        printf("3. Different parts and odd parts (Euler)\n");
        printf("4. Quit\n");
        read_line("Choice (Enter for 1): ", line, sizeof line);
        if (line[0] == '\0' || strcmp(line, "1") == 0) {
            list_choice();
        } else if (strcmp(line, "2") == 0) {
            count_choice();
        } else if (strcmp(line, "3") == 0) {
            euler_choice();
        } else if (strcmp(line, "4") == 0 || strcmp(line, "q") == 0) {
            printf("Bye.\n");
            return 0;
        } else {
            printf("  Please type 1, 2, 3 or 4.\n");
        }
    }
}
