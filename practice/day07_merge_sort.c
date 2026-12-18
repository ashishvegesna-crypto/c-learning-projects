/* Day 7: merge sort with recursion
 *
 * Merge sort splits the list in half, sorts each half (by calling itself),
 * then merges the two sorted halves by taking the smaller front number
 * each time. A list of one number is already sorted, so the recursion
 * stops there.
 *
 * Choice 1 sorts numbers you type and shows every split and merge,
 * indented by how deep the recursion is.
 * Choice 2 sorts a big random list without printing it, and compares the
 * number of comparisons with insertion sort (from day06_sort_compare.c).
 *
 * Shows: recursion on two halves, a helper array from malloc that is
 *        freed at the end, and why n log n grows much slower than n * n.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit, malloc, free, rand, srand */
#include <string.h>   /* strchr, strcspn */
#include <time.h>     /* time */

#define MAX_TYPED 16
#define MAX_RANDOM 20000

long long comparisons;     /* counted by merge() and insertion_sort() */
int show_steps;            /* 1: print every split and merge */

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

/* Print list[from] .. list[to - 1] after some spaces for the depth. */
void show_part(const char *label, const int list[], int from, int to, int depth)
{
    printf("%*s%s [", depth * 2, "", label);
    for (int i = from; i < to; i++) {
        printf(i == from ? "%d" : " %d", list[i]);
    }
    printf("]\n");
}

/* Merge the sorted parts list[from..middle-1] and list[middle..to-1].
 * The result goes into help first, then is copied back into list. */
void merge(int list[], int help[], int from, int middle, int to)
{
    int left = from;
    int right = middle;
    int out = from;

    while (left < middle && right < to) {
        comparisons++;
        if (list[left] <= list[right]) {     /* <= keeps equal numbers in order */
            help[out++] = list[left++];
        } else {
            help[out++] = list[right++];
        }
    }
    /* One half is used up: copy what is left of the other one. */
    while (left < middle) {
        help[out++] = list[left++];
    }
    while (right < to) {
        help[out++] = list[right++];
    }
    for (int i = from; i < to; i++) {
        list[i] = help[i];
    }
}

/* Sort list[from] .. list[to - 1]. */
void merge_sort(int list[], int help[], int from, int to, int depth)
{
    if (to - from < 2) {
        return;                              /* 0 or 1 number: already sorted */
    }
    int middle = from + (to - from) / 2;

    if (show_steps) {
        show_part("split", list, from, to, depth);
    }
    merge_sort(list, help, from, middle, depth + 1);
    merge_sort(list, help, middle, to, depth + 1);
    merge(list, help, from, middle, to);
    if (show_steps) {
        show_part("merged", list, from, to, depth);
    }
}

void insertion_sort(int list[], int count)
{
    for (int i = 1; i < count; i++) {
        int value = list[i];
        int j = i - 1;
        while (j >= 0) {
            comparisons++;
            if (list[j] <= value) {
                break;
            }
            list[j + 1] = list[j];
            j--;
        }
        list[j + 1] = value;
    }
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
    int list[MAX_TYPED], help[MAX_TYPED];
    int count = ask_whole("How many numbers (2 to 16): ", 2, MAX_TYPED);

    for (int i = 0; i < count; i++) {
        char question[50];
        snprintf(question, sizeof question, "Number %d (-999 to 999): ", i + 1);
        list[i] = ask_whole(question, -999, 999);
    }

    printf("\n");
    comparisons = 0;
    show_steps = 1;
    merge_sort(list, help, 0, count, 0);

    show_part("\nSorted:", list, 0, count, 0);
    printf("Comparisons: %lld\n", comparisons);
}

void sort_random_numbers(void)
{
    int count = ask_whole("How many random numbers (2 to 20000): ", 2, MAX_RANDOM);

    /* Two copies of the same list, one for each method, plus a helper. */
    int *first = malloc(count * sizeof *first);
    int *second = malloc(count * sizeof *second);
    int *help = malloc(count * sizeof *help);
    if (first == NULL || second == NULL || help == NULL) {
        printf("  Not enough memory.\n");
        free(first);                         /* free(NULL) is allowed and does nothing */
        free(second);
        free(help);
        return;
    }
    for (int i = 0; i < count; i++) {
        first[i] = rand() % 100000;
        second[i] = first[i];
    }

    show_steps = 0;
    comparisons = 0;
    merge_sort(first, help, 0, count, 0);
    long long merge_count = comparisons;

    comparisons = 0;
    insertion_sort(second, count);
    long long insertion_count = comparisons;

    printf("  Merge sort:     %12lld comparisons (%s)\n", merge_count,
           is_sorted(first, count) ? "sorted" : "NOT sorted");
    printf("  Insertion sort: %12lld comparisons (%s)\n", insertion_count,
           is_sorted(second, count) ? "sorted" : "NOT sorted");
    if (merge_count > 0) {
        printf("  Insertion sort needed %.1f times as many.\n",
               (double)insertion_count / merge_count);
    }

    free(first);
    free(second);
    free(help);
}

int main(void)
{
    srand((unsigned)time(NULL));

    while (1) {
        printf("\n1. Sort numbers I type (shows every step)\n"
               "2. Sort a big random list and compare with insertion sort\n"
               "3. Quit\n");
        int choice = ask_whole("Choose 1 to 3: ", 1, 3);

        if (choice == 1) {
            sort_typed_numbers();
        } else if (choice == 2) {
            sort_random_numbers();
        } else {
            printf("Goodbye!\n");
            return 0;
        }
    }
}
