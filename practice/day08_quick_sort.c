/* Day 8: quick sort, and why the choice of pivot matters
 *
 * Quick sort picks one number, the "pivot", and moves every smaller
 * number to its left and every bigger one to its right ("partition").
 * The pivot is then in its final place, and the two sides are sorted the
 * same way by calling quick_sort again. Unlike merge sort
 * (day07_merge_sort.c) it needs no helper array.
 *
 * This version puts the pivot at the end of the part and then walks
 * through the part once, keeping smaller numbers at the front.
 *
 * The pivot can be the last number of each part, or the middle one.
 * On a random list both are fast. On a list that is already sorted, the
 * last number is always the biggest, so one side is empty every time and
 * quick sort becomes as slow as bubble sort. Choice 2 shows this.
 *
 * Shows: recursion, swapping through pointers, counting work with a
 *        global variable, and testing a sort on more than one kind of list.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit, malloc, free, rand, srand */
#include <string.h>   /* strchr, strcspn */
#include <time.h>     /* time */

#define MAX_TYPED 16
#define BIG_LIST 5000     /* not more: a sorted list with the last pivot
                             would make the recursion 5000 calls deep */

typedef enum { LAST, MIDDLE } Pivot;

long long comparisons;    /* counted in partition() */
int show_steps;           /* 1: print every partition */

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

void swap(int *a, int *b)
{
    int temp = *a;
    *a = *b;
    *b = temp;
}

/* Print list[low..high] with an indent of 2 spaces per level. */
void show_part(const char *label, const int list[], int low, int high, int depth)
{
    printf("%*s%s", depth * 2, "", label);
    for (int i = low; i <= high; i++) {
        printf(" %d", list[i]);
    }
    printf("\n");
}

/* Partition list[low..high] around the pivot that is at list[high].
 * Returns the place where the pivot ends up. */
int partition(int list[], int low, int high)
{
    int pivot = list[high];
    int next_small = low;          /* where the next smaller number goes */

    for (int i = low; i < high; i++) {
        comparisons++;
        if (list[i] < pivot) {
            swap(&list[i], &list[next_small]);
            next_small++;
        }
    }
    swap(&list[next_small], &list[high]);   /* the pivot goes between */
    return next_small;
}

void quick_sort(int list[], int low, int high, Pivot choice, int depth)
{
    if (low >= high) {
        return;                    /* 0 or 1 numbers: already sorted */
    }
    if (choice == MIDDLE) {
        int middle = low + (high - low) / 2;
        swap(&list[middle], &list[high]);   /* partition() wants it at the end */
    }
    if (show_steps) {
        printf("%*sPivot %d in:", depth * 2, "", list[high]);
        for (int i = low; i <= high; i++) {
            printf(" %d", list[i]);
        }
        printf("\n");
    }

    int place = partition(list, low, high);

    if (show_steps) {
        printf("%*s  ->", depth * 2, "");
        for (int i = low; i < place; i++) {
            printf(" %d", list[i]);
        }
        printf(" [%d]", list[place]);
        for (int i = place + 1; i <= high; i++) {
            printf(" %d", list[i]);
        }
        printf("\n");
    }

    quick_sort(list, low, place - 1, choice, depth + 1);
    quick_sort(list, place + 1, high, choice, depth + 1);
}

int is_sorted(const int list[], int count)
{
    for (int i = 1; i < count; i++) {
        if (list[i - 1] > list[i]) {
            return 0;
        }
    }
    return 1;
}

void sort_typed_numbers(void)
{
    int list[MAX_TYPED];
    char question[60];

    snprintf(question, sizeof question, "How many numbers (1 to %d): ", MAX_TYPED);
    int count = ask_whole(question, 1, MAX_TYPED);
    for (int i = 0; i < count; i++) {
        snprintf(question, sizeof question, "Number %d (-999 to 999): ", i + 1);
        list[i] = ask_whole(question, -999, 999);
    }
    int choice = ask_whole("Pivot: 1 = last number, 2 = middle number: ",
                           1, 2);

    printf("\n");
    show_part("Start:", list, 0, count - 1, 0);
    comparisons = 0;
    show_steps = 1;
    quick_sort(list, 0, count - 1, choice == 1 ? LAST : MIDDLE, 0);
    show_part("Sorted:", list, 0, count - 1, 0);
    printf("Comparisons: %lld\n", comparisons);
}

/* Sort a copy of list with one pivot choice. Returns the comparisons. */
long long count_comparisons(const int list[], int *copy, int count, Pivot choice)
{
    for (int i = 0; i < count; i++) {
        copy[i] = list[i];
    }
    comparisons = 0;
    quick_sort(copy, 0, count - 1, choice, 0);
    if (!is_sorted(copy, count)) {
        printf("  Something went wrong: the list is NOT sorted.\n");
    }
    return comparisons;
}

void compare_pivots(void)
{
    int *list = malloc(BIG_LIST * sizeof *list);
    int *copy = malloc(BIG_LIST * sizeof *copy);
    if (list == NULL || copy == NULL) {
        printf("  Not enough memory.\n");
        free(list);                /* free(NULL) is allowed and does nothing */
        free(copy);
        return;
    }
    show_steps = 0;

    printf("\n  %d numbers           pivot = last   pivot = middle\n", BIG_LIST);
    for (int kind = 0; kind < 3; kind++) {
        const char *name;
        for (int i = 0; i < BIG_LIST; i++) {
            if (kind == 0) {
                list[i] = rand() % 100000;
            } else if (kind == 1) {
                list[i] = i;               /* already sorted */
            } else {
                list[i] = BIG_LIST - i;    /* sorted backwards */
            }
        }
        name = kind == 0 ? "random" : kind == 1 ? "already sorted" : "backwards";

        long long last = count_comparisons(list, copy, BIG_LIST, LAST);
        long long middle = count_comparisons(list, copy, BIG_LIST, MIDDLE);
        printf("  %-18s %14lld %16lld\n", name, last, middle);
    }
    printf("  A sorted list with the last number as pivot needs about n * n / 2\n"
           "  comparisons (%lld), like bubble sort. The middle pivot avoids it.\n",
           (long long)BIG_LIST * (BIG_LIST - 1) / 2);

    free(list);
    free(copy);
}

int main(void)
{
    srand((unsigned)time(NULL));

    while (1) {
        printf("\n1. Sort numbers I type (shows every partition)\n"
               "2. Compare the two pivots on random and sorted lists\n"
               "3. Quit\n");
        int choice = ask_whole("Choose 1 to 3: ", 1, 3);

        if (choice == 1) {
            sort_typed_numbers();
        } else if (choice == 2) {
            compare_pivots();
        } else {
            printf("Goodbye!\n");
            return 0;
        }
    }
}
