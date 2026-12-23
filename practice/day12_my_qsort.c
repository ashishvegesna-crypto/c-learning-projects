/* Day 12: my own qsort and bsearch with void pointers
 *
 * day07_function_pointers.c uses the library's qsort. qsort can sort an
 * array of ANY type, even a struct it has never heard of. How?
 *
 *     void qsort(void *base, size_t count, size_t size,
 *                int (*compare)(const void *, const void *));
 *
 * - base is a void pointer: the address of the first element, with no
 *   type. A void pointer cannot be used with * or [] directly.
 * - size is how many bytes one element takes, so element i starts at
 *   (unsigned char *)base + i * size. An unsigned char is exactly one
 *   byte, which is why the pointer is turned into one before adding.
 * - compare is a function pointer. qsort never looks inside an element
 *   itself: it hands two addresses to compare, which knows the real type
 *   and returns a negative number, 0 or a positive number.
 * - Elements are moved with memcpy, byte by byte, so any type works.
 *
 * my_sort() below does the same with insertion sort, and my_search() is
 * a binary search like bsearch. Both are checked against the library on
 * int, double, strings and a struct.
 *
 * A trap: a compare function for ints is often written as
 *     return *(const int *)a - *(const int *)b;
 * but the subtraction can overflow (INT_MIN - 1 does not fit in an int),
 * so the order comes out wrong. (x > y) - (x < y) never overflows. The
 * program shows both.
 *
 * Shows: void pointers, pointer arithmetic on unsigned char, memcpy,
 *        malloc for a temporary element, function pointers, and const.
 */

#include <stdio.h>
#include <stdlib.h>   /* qsort, bsearch, malloc, free, strtol */
#include <string.h>   /* memcpy, memcmp, strcmp, strchr, strcspn */
#include <limits.h>   /* INT_MIN, INT_MAX */

#define MAX_NUMBERS 20

typedef int (*CompareFn)(const void *, const void *);

long compare_calls = 0;   /* counted by the compare functions */

/* ---------- the generic functions ---------- */

/* The address of element i. */
void *element(void *base, size_t i, size_t size)
{
    return (unsigned char *)base + i * size;
}

/* Insertion sort on any type. Returns 0 if there was no memory. */
int my_sort(void *base, size_t count, size_t size, CompareFn compare)
{
    if (count < 2) {
        return 1;
    }
    unsigned char *held = malloc(size);   /* room for one element */
    if (held == NULL) {
        return 0;
    }
    for (size_t i = 1; i < count; i++) {
        memcpy(held, element(base, i, size), size);
        size_t j = i;
        /* Move bigger elements one place to the right. */
        while (j > 0 && compare(element(base, j - 1, size), held) > 0) {
            memcpy(element(base, j, size), element(base, j - 1, size), size);
            j--;
        }
        memcpy(element(base, j, size), held, size);
    }
    free(held);
    return 1;
}

/* Binary search on a sorted array of any type. Returns the address of a
 * matching element, or NULL. *steps counts the elements looked at. */
void *my_search(const void *key, void *base, size_t count, size_t size,
                CompareFn compare, int *steps)
{
    size_t low = 0, high = count;   /* the answer is in [low, high) */
    *steps = 0;
    while (low < high) {
        size_t mid = low + (high - low) / 2;
        void *p = element(base, mid, size);
        int c = compare(key, p);
        (*steps)++;
        if (c == 0) {
            return p;
        }
        if (c < 0) {
            high = mid;
        } else {
            low = mid + 1;
        }
    }
    return NULL;
}

/* ---------- compare functions, one for each type ---------- */

int compare_int(const void *a, const void *b)
{
    int x = *(const int *)a;
    int y = *(const int *)b;
    compare_calls++;
    return (x > y) - (x < y);
}

/* The trap: x - y can overflow. */
int compare_int_minus(const void *a, const void *b)
{
    compare_calls++;
    /* Done in long long and cut back to int, which is what the plain
     * int subtraction does on usual computers, without the undefined
     * behaviour of a real overflow. */
    long long d = (long long)*(const int *)a - *(const int *)b;
    return (int)(unsigned int)(unsigned long long)d;
}

int compare_double(const void *a, const void *b)
{
    double x = *(const double *)a;
    double y = *(const double *)b;
    compare_calls++;
    return (x > y) - (x < y);
}

/* The array holds char pointers, so each element is a char * and the
 * compare function gets the address of one: a char **. */
int compare_string(const void *a, const void *b)
{
    const char *x = *(const char *const *)a;
    const char *y = *(const char *const *)b;
    compare_calls++;
    return strcmp(x, y);
}

typedef struct {
    char name[16];
    int mark;
} Student;

/* Highest mark first, and A to Z when the marks are the same. */
int compare_student(const void *a, const void *b)
{
    const Student *x = a;   /* a void pointer turns into any pointer */
    const Student *y = b;
    compare_calls++;
    if (x->mark != y->mark) {
        return (y->mark > x->mark) - (y->mark < x->mark);
    }
    return strcmp(x->name, y->name);
}

/* ---------- checking against the library ---------- */

int checks = 0, failed = 0;

void check(int ok, const char *what)
{
    checks++;
    if (!ok) {
        failed++;
        printf("  FAILED: %s\n", what);
    }
}

/* Sort two copies, one with my_sort and one with qsort, and compare the
 * bytes. */
void check_sort(const void *data, size_t count, size_t size, CompareFn compare,
                const char *what)
{
    unsigned char *mine = malloc(count * size);
    unsigned char *theirs = malloc(count * size);
    if (mine == NULL || theirs == NULL) {
        printf("  Not enough memory for %s.\n", what);
        free(mine);
        free(theirs);
        return;
    }
    memcpy(mine, data, count * size);
    memcpy(theirs, data, count * size);
    compare_calls = 0;
    int ok = my_sort(mine, count, size, compare);
    long mine_calls = compare_calls;
    compare_calls = 0;
    qsort(theirs, count, size, compare);
    long their_calls = compare_calls;
    check(ok && memcmp(mine, theirs, count * size) == 0, what);
    printf("  %-28s %3zu elements of %2zu bytes: same as qsort? %s"
           "  (compares: mine %ld, qsort %ld)\n",
           what, count, size, ok && memcmp(mine, theirs, count * size) == 0 ? "yes" : "NO",
           mine_calls, their_calls);
    free(mine);
    free(theirs);
}

void run_checks(void)
{
    printf("Checking my_sort against qsort:\n");

    int ints[] = {42, -7, 0, 19, 42, INT_MAX, -100, 3, INT_MIN, 8};
    check_sort(ints, sizeof ints / sizeof ints[0], sizeof ints[0], compare_int, "int");

    double doubles[] = {3.14, -2.5, 0.001, 1e10, -1e-3, 2.71, 0.0};
    check_sort(doubles, sizeof doubles / sizeof doubles[0], sizeof doubles[0],
               compare_double, "double");

    const char *words[] = {"while", "for", "if", "do", "switch", "case", "break",
                           "char", "int", "return"};
    check_sort(words, sizeof words / sizeof words[0], sizeof words[0],
               compare_string, "char * (strings)");

    Student class[] = {{"Ravi", 78}, {"Asha", 91}, {"Kiran", 78}, {"Meena", 65},
                       {"Bala", 91}, {"Divya", 84}};
    check_sort(class, sizeof class / sizeof class[0], sizeof class[0],
               compare_student, "Student (mark, then name)");

    /* 200 random ints with many repeats. */
    int many[200];
    srand(12);
    for (int i = 0; i < 200; i++) {
        many[i] = rand() % 50 - 25;
    }
    check_sort(many, 200, sizeof many[0], compare_int, "200 random ints");

    /* Print the sorted students. */
    my_sort(class, sizeof class / sizeof class[0], sizeof class[0], compare_student);
    printf("\n  Students by mark, then name:");
    for (size_t i = 0; i < sizeof class / sizeof class[0]; i++) {
        printf(" %s %d%s", class[i].name, class[i].mark,
               i + 1 < sizeof class / sizeof class[0] ? "," : "\n");
    }

    /* my_search against bsearch: every word, and some that are missing. */
    size_t nwords = sizeof words / sizeof words[0];
    my_sort(words, nwords, sizeof words[0], compare_string);
    const char *keys[] = {"do", "int", "while", "break", "goto", "a", "zzz"};
    int agree = 1;
    for (size_t k = 0; k < sizeof keys / sizeof keys[0]; k++) {
        int steps;
        void *mine = my_search(&keys[k], words, nwords, sizeof words[0],
                               compare_string, &steps);
        void *theirs = bsearch(&keys[k], words, nwords, sizeof words[0], compare_string);
        if (mine != theirs) {
            agree = 0;
        }
    }
    check(agree, "my_search finds the same words as bsearch");
    printf("  my_search finds the same %zu words as bsearch? %s\n",
           sizeof keys / sizeof keys[0], agree ? "yes" : "NO");

    /* Search for a student: the key is a whole Student. */
    Student key = {"Kiran", 78};
    int steps;
    Student *found = my_search(&key, class, sizeof class / sizeof class[0],
                               sizeof class[0], compare_student, &steps);
    check(found != NULL && strcmp(found->name, "Kiran") == 0, "find a student");
    if (found != NULL) {
        printf("  Found %s with %d marks at place %td after %d step%s.\n",
               found->name, found->mark, found - class + 1, steps, steps == 1 ? "" : "s");
    }

    printf("%d checks, %d failed.\n", checks, failed);
}

/* ---------- the subtraction trap ---------- */

void show_trap(void)
{
    int list[] = {5, INT_MIN, 2, INT_MAX, -3};
    size_t n = sizeof list / sizeof list[0];
    int a[5], b[5];
    memcpy(a, list, sizeof list);
    memcpy(b, list, sizeof list);
    my_sort(a, n, sizeof a[0], compare_int);
    my_sort(b, n, sizeof b[0], compare_int_minus);

    printf("\nThe x - y trap, sorting 5 2 -3 and the smallest and largest int:\n");
    printf("  (x > y) - (x < y):");
    for (size_t i = 0; i < n; i++) {
        printf(" %d", a[i]);
    }
    printf("\n  x - y:            ");
    for (size_t i = 0; i < n; i++) {
        printf(" %d", b[i]);
    }
    long long d = (long long)INT_MAX - INT_MIN;
    printf("\n  INT_MAX - INT_MIN is %lld, which does not fit in an int (biggest %d),\n"
           "  so x - y says INT_MAX is smaller and the list comes out in the wrong order.\n",
           d, INT_MAX);
}

/* ---------- typed numbers ---------- */

/* Read one line. Returns 0 if the input has ended. */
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

/* Read up to MAX_NUMBERS whole numbers from a line. Returns how many, or
 * -1 (with a message) if something is not a whole number. */
int parse_numbers(const char *line, int number[])
{
    int count = 0;
    const char *p = line;
    while (1) {
        while (*p == ' ' || *p == ',' || *p == '\t') {
            p++;
        }
        if (*p == '\0') {
            return count;
        }
        char *end;
        long value = strtol(p, &end, 10);
        if (end == p || (*end != '\0' && *end != ' ' && *end != ',' && *end != '\t')) {
            printf("  Only whole numbers, please, split by spaces.\n");
            return -1;
        }
        if (value < -1000000000L || value > 1000000000L) {
            printf("  Keep each number between -1000000000 and 1000000000.\n");
            return -1;
        }
        if (count == MAX_NUMBERS) {
            printf("  Only the first %d numbers are used.\n", MAX_NUMBERS);
            return count;
        }
        number[count++] = (int)value;
        p = end;
    }
}

void typed_numbers(void)
{
    char line[400];
    int number[MAX_NUMBERS];
    int count;

    while (1) {
        if (!read_line("\nType up to 20 whole numbers (Enter for 31 4 15 9 26 5 35): ",
                       line, sizeof line)) {
            return;
        }
        if (line[0] == '\0') {
            strcpy(line, "31 4 15 9 26 5 35");
        }
        count = parse_numbers(line, number);
        if (count > 0) {
            break;
        }
        if (count == 0) {
            printf("  There were no numbers in that line.\n");
        }
    }

    compare_calls = 0;
    my_sort(number, (size_t)count, sizeof number[0], compare_int);
    printf("  Sorted with my_sort:");
    for (int i = 0; i < count; i++) {
        printf(" %d", number[i]);
    }
    printf("  (%ld compares)\n", compare_calls);

    while (1) {
        if (!read_line("Number to look for (Enter to stop): ", line, sizeof line) ||
            line[0] == '\0') {
            return;
        }
        char *end;
        long value = strtol(line, &end, 10);
        if (end == line || *end != '\0' || value < INT_MIN || value > INT_MAX) {
            printf("  Please type one whole number.\n");
            continue;
        }
        int key = (int)value, steps;
        int *found = my_search(&key, number, (size_t)count, sizeof number[0],
                               compare_int, &steps);
        if (found != NULL) {
            printf("  %d is at place %td, found after looking at %d number%s.\n",
                   key, found - number + 1, steps, steps == 1 ? "" : "s");
        } else {
            printf("  %d is not in the list (looked at %d numbers).\n", key, steps);
        }
    }
}

int main(void)
{
    run_checks();
    show_trap();
    typed_numbers();
    printf("Bye!\n");
    return failed == 0 ? 0 : 1;
}
