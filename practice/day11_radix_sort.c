/* Day 11: counting sort and radix sort, sorting without comparing
 *
 * Every sort so far (bubble, selection, insertion, merge, quick, heap)
 * works by comparing two numbers and deciding which goes first. Those
 * sorts can never do better than about n x log2(n) comparisons.
 *
 * Counting sort does not compare at all. When the values are small
 * whole numbers, such as marks from 0 to 100:
 *   1. count[v] = how many times the value v appears.
 *   2. Add the counts up from the left, so count[v] becomes the number
 *      of values that are v or smaller. That is the place just after
 *      the last v in the sorted list.
 *   3. Go through the list from the END, and put each value v at
 *      place count[v] - 1, then make count[v] one smaller.
 * Going from the end keeps equal values in the order they came in.
 * That is called a "stable" sort, and radix sort needs it.
 *
 * Radix sort uses counting sort on one digit at a time: first sort by
 * the ones digit, then by the tens digit, then the hundreds, and so on.
 * Because each pass is stable, numbers with the same tens digit stay in
 * the order of their ones digit, so after the last digit everything is
 * in order. A number with 6 digits needs only 6 passes over the list,
 * however long the list is.
 *
 * Shows: an array of counts indexed by a value, adding counts up into
 *        places, a helper array from malloc, / and % to take out one
 *        digit, structs sorted by one field, and qsort with a compare
 *        function that counts its calls.
 */

#include <stdio.h>
#include <stdlib.h>   /* malloc, free, qsort, rand, srand, strtol */
#include <string.h>   /* strchr, strcspn, memcpy */
#include <time.h>     /* time */

#define MAX_TYPED 16
#define MAX_VALUE 999999
#define BIG_COUNT 20000
#define MAX_MARK 100

/* Read one line. Returns 0 if the input has ended. */
int read_line(const char *question, char *line, int size)
{
    printf("%s", question);
    if (fgets(line, size, stdin) == NULL) {
        printf("\n");
        return 0;
    }
    if (strchr(line, '\n') == NULL) {
        /* The line was too long: throw away the rest of it. */
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    line[strcspn(line, "\n")] = '\0';
    line[strcspn(line, "\r")] = '\0';
    return 1;
}

void print_list(const char *label, const int a[], int n)
{
    printf("%s", label);
    for (int i = 0; i < n; i++) {
        printf(" %d", a[i]);
    }
    printf("\n");
}

/* One pass of radix sort: a stable counting sort of a[] by the digit at
 * place (1, 10, 100, ...), using out[] as room to work in. Returns the
 * number of times a value was read or written. */
long counting_pass(int a[], int n, int place, int out[], int show)
{
    int count[10] = {0};
    long moves = 0;

    for (int i = 0; i < n; i++) {
        count[(a[i] / place) % 10]++;
        moves++;
    }
    if (show) {
        printf("    How many have each digit:");
        for (int d = 0; d < 10; d++) {
            printf(" %d:%d", d, count[d]);
        }
        printf("\n");
    }
    for (int d = 1; d < 10; d++) {
        count[d] += count[d - 1];
    }
    for (int i = n - 1; i >= 0; i--) {
        int d = (a[i] / place) % 10;
        count[d]--;
        out[count[d]] = a[i];
        moves++;
    }
    memcpy(a, out, (size_t)n * sizeof a[0]);
    moves += n;
    return moves;
}

/* Radix sort of numbers from 0 to MAX_VALUE. Returns the moves made, or
 * -1 if there is no memory. */
long radix_sort(int a[], int n, int show)
{
    if (n < 2) {
        return 0;
    }
    int *out = malloc((size_t)n * sizeof *out);
    if (out == NULL) {
        return -1;
    }
    int biggest = a[0];
    for (int i = 1; i < n; i++) {
        if (a[i] > biggest) {
            biggest = a[i];
        }
    }

    long moves = 0;
    int pass = 1;
    const char *names[] = {"ones", "tens", "hundreds", "thousands",
                           "ten thousands", "hundred thousands"};
    for (int place = 1; biggest / place > 0; place *= 10) {
        if (show) {
            printf("\n  Pass %d, by the %s digit:\n", pass, names[pass - 1]);
        }
        moves += counting_pass(a, n, place, out, show);
        if (show) {
            print_list("    After:", a, n);
        }
        pass++;
    }
    free(out);
    return moves;
}

/* --- Counting sort on a struct field, to show that it is stable --- */

typedef struct {
    const char *name;
    int mark;
} Student;

void counting_sort_marks(const Student in[], int n, Student out[])
{
    int count[MAX_MARK + 1] = {0};
    for (int i = 0; i < n; i++) {
        count[in[i].mark]++;
    }
    for (int m = 1; m <= MAX_MARK; m++) {
        count[m] += count[m - 1];
    }
    for (int i = n - 1; i >= 0; i--) {
        count[in[i].mark]--;
        out[count[in[i].mark]] = in[i];
    }
}

void stable_example(void)
{
    const Student students[] = {
        {"Asha", 82}, {"Ravi", 67}, {"Meena", 82}, {"John", 91},
        {"Priya", 67}, {"Kiran", 82}, {"Sana", 74},
    };
    int n = (int)(sizeof students / sizeof students[0]);
    Student sorted[sizeof students / sizeof students[0]];

    counting_sort_marks(students, n, sorted);
    printf("\nCounting sort of marks from 0 to %d (names with the same mark keep their order):\n",
           MAX_MARK);
    printf("  As typed:  ");
    for (int i = 0; i < n; i++) {
        printf(" %s %d%s", students[i].name, students[i].mark, i < n - 1 ? "," : "\n");
    }
    printf("  Sorted:    ");
    for (int i = 0; i < n; i++) {
        printf(" %s %d%s", sorted[i].name, sorted[i].mark, i < n - 1 ? "," : "\n");
    }
}

/* --- Many random numbers: radix sort against qsort --- */

static long compares = 0;

int compare_ints(const void *x, const void *y)
{
    int a = *(const int *)x;
    int b = *(const int *)y;
    compares++;
    return (a > b) - (a < b);
}

void big_test(void)
{
    int *a = malloc(BIG_COUNT * sizeof *a);
    int *b = malloc(BIG_COUNT * sizeof *b);
    if (a == NULL || b == NULL) {
        printf("Not enough memory for the big test.\n");
        free(a);
        free(b);
        return;
    }
    for (int i = 0; i < BIG_COUNT; i++) {
        /* rand() may only go up to 32767, so join two of them. */
        a[i] = (int)(((long)rand() * 32768L + rand()) % (MAX_VALUE + 1));
        b[i] = a[i];
    }

    long moves = radix_sort(a, BIG_COUNT, 0);
    compares = 0;
    qsort(b, BIG_COUNT, sizeof b[0], compare_ints);

    int same = 1;
    for (int i = 0; i < BIG_COUNT; i++) {
        if (a[i] != b[i] || (i > 0 && a[i - 1] > a[i])) {
            same = 0;
        }
    }
    printf("\n%d random numbers from 0 to %d:\n", BIG_COUNT, MAX_VALUE);
    /* Each pass reads every value twice and writes it once. */
    printf("  Radix sort: %ld passes, %ld values read or written, no comparisons\n",
           moves / (3L * BIG_COUNT), moves);
    printf("  qsort:      %ld comparisons\n", compares);
    printf("  %s\n", same ? "Both give the same sorted list." : "The two lists are DIFFERENT!");
    free(a);
    free(b);
}

/* Read up to MAX_TYPED numbers from 0 to MAX_VALUE. Returns how many, or
 * -1 (with a message) if the line is wrong. */
int parse_numbers(const char *line, int a[])
{
    int n = 0;
    const char *p = line;
    while (1) {
        while (*p == ' ' || *p == ',') {
            p++;
        }
        if (*p == '\0') {
            return n;
        }
        char *end;
        long value = strtol(p, &end, 10);
        if (end == p || (*end != '\0' && *end != ' ' && *end != ',')) {
            printf("  Please type only whole numbers.\n");
            return -1;
        }
        if (value < 0 || value > MAX_VALUE) {
            printf("  Each number must be from 0 to %d (not %ld).\n", MAX_VALUE, value);
            return -1;
        }
        if (n == MAX_TYPED) {
            printf("  Please type at most %d numbers.\n", MAX_TYPED);
            return -1;
        }
        a[n++] = (int)value;
        p = end;
    }
}

int main(void)
{
    char line[300];
    int a[MAX_TYPED];
    int n = -1;

    srand((unsigned)time(NULL));
    printf("Radix sort, one digit at a time\n");
    printf("Type up to %d numbers from 0 to %d (Enter for an example).\n", MAX_TYPED, MAX_VALUE);
    while (n < 0) {
        if (!read_line("Numbers: ", line, sizeof line)) {
            return 0;
        }
        if (line[0] == '\0') {
            strcpy(line, "170 45 75 90 802 24 2 66");
        }
        n = parse_numbers(line, a);
        if (n == 0) {
            printf("  Please type at least one number.\n");
            n = -1;
        }
    }

    print_list("\n  To sort:", a, n);
    if (radix_sort(a, n, 1) < 0) {
        printf("Not enough memory.\n");
        return 1;
    }
    print_list("\n  Sorted:", a, n);

    stable_example();
    big_test();
    return 0;
}
