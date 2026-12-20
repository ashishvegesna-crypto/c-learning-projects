/* Day 9: heap sort with a binary heap kept in an array
 *
 * A "max heap" is a tree where every parent is at least as big as its
 * children, so the biggest number is always at the top. It needs no
 * pointers: it lives in a plain array, and the tree is only a way of
 * looking at the positions.
 *   the top is at index 0
 *   the children of index i are at 2*i + 1 and 2*i + 2
 *   the parent of index i is at (i - 1) / 2
 *
 * Heap sort works in two parts:
 *   1. Turn the list into a heap. Start at the last parent and "sift it
 *      down": swap it with its bigger child until it is bigger than both.
 *   2. Swap the top (the biggest) with the last number of the heap. That
 *      number is now in its final place, so the heap gets one shorter.
 *      Sift the new top down, and repeat.
 *
 * Unlike quick sort (day08_quick_sort.c) it never gets slow on a sorted
 * list, and unlike merge sort (day07_merge_sort.c) it needs no helper
 * array. The price is that it jumps around the array a lot.
 *
 * Shows: a tree stored in an array with index formulas, a loop that
 *        sifts a number down, and drawing the heap row by row.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit, rand, srand */
#include <string.h>   /* strchr, strcspn */
#include <time.h>     /* time */

#define MAX_TYPED 15
#define BIG_COUNT 20000

long long comparisons;
int show_steps;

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

/* Read up to max whole numbers from one line. Returns how many, or -1 if
 * something on the line is not a whole number or there are too many. */
int read_numbers(const char *line, int numbers[], int max)
{
    int count = 0;
    const char *p = line;
    while (1) {
        char *end;
        long value = strtol(p, &end, 10);
        if (end == p) {
            break;                          /* nothing more to read */
        }
        if (count == max || value < -9999 || value > 9999) {
            return -1;
        }
        numbers[count++] = (int)value;
        p = end;
    }
    /* Only spaces may be left over. */
    while (*p == ' ' || *p == '\t') {
        p++;
    }
    return *p == '\0' ? count : -1;
}

void print_list(const char *label, const int a[], int n, int heap_size)
{
    printf("%-12s", label);
    for (int i = 0; i < n; i++) {
        if (i == heap_size) {
            printf(" |");                   /* numbers after | are in their final place */
        }
        printf(" %d", a[i]);
    }
    printf("\n");
}

/* Draw the heap as rows: the top, then its 2 children, then 4, and so on. */
void draw_heap(const int a[], int heap_size)
{
    int row_start = 0, row_length = 1;
    while (row_start < heap_size) {
        printf("    ");
        for (int i = row_start; i < row_start + row_length && i < heap_size; i++) {
            printf("%d ", a[i]);
        }
        printf("\n");
        row_start += row_length;
        row_length *= 2;
    }
}

/* Move a[i] down until it is bigger than both its children. Only the first
 * heap_size numbers belong to the heap. */
void sift_down(int a[], int i, int heap_size)
{
    while (1) {
        int left = 2 * i + 1;
        int right = 2 * i + 2;
        int biggest = i;
        if (left < heap_size) {
            comparisons++;
            if (a[left] > a[biggest]) {
                biggest = left;
            }
        }
        if (right < heap_size) {
            comparisons++;
            if (a[right] > a[biggest]) {
                biggest = right;
            }
        }
        if (biggest == i) {
            return;                         /* the parent is the biggest: done */
        }
        if (show_steps) {
            printf("    swap %d with its bigger child %d\n", a[i], a[biggest]);
        }
        int keep = a[i];
        a[i] = a[biggest];
        a[biggest] = keep;
        i = biggest;                        /* carry on from where it moved to */
    }
}

void heap_sort(int a[], int n)
{
    /* Part 1: the last parent is at n / 2 - 1. Leaves are heaps already. */
    for (int i = n / 2 - 1; i >= 0; i--) {
        if (show_steps) {
            printf("  sift down %d (index %d)\n", a[i], i);
        }
        sift_down(a, i, n);
    }
    if (show_steps) {
        print_list("\nHeap:", a, n, n);
        draw_heap(a, n);
        printf("\nPart 2: take the biggest off the top\n");
    }

    /* Part 2: move the biggest to the end, one at a time. */
    for (int end = n - 1; end > 0; end--) {
        int keep = a[0];
        a[0] = a[end];
        a[end] = keep;
        if (show_steps) {
            printf("  %d is the biggest left: it goes to place %d\n", keep, end + 1);
        }
        sift_down(a, 0, end);
        if (show_steps) {
            print_list("", a, n, end);
        }
    }
}

int is_sorted(const int a[], int n)
{
    for (int i = 1; i < n; i++) {
        if (a[i - 1] > a[i]) {
            return 0;
        }
    }
    return 1;
}

/* Sort BIG_COUNT numbers in three starting orders and count comparisons. */
void big_test(void)
{
    static int a[BIG_COUNT];
    const char *names[3] = {"random", "already sorted", "backwards"};

    show_steps = 0;
    printf("\nHeap sort on %d numbers:\n", BIG_COUNT);
    for (int kind = 0; kind < 3; kind++) {
        for (int i = 0; i < BIG_COUNT; i++) {
            if (kind == 0) {
                a[i] = rand() % 100000;
            } else if (kind == 1) {
                a[i] = i;
            } else {
                a[i] = BIG_COUNT - i;
            }
        }
        comparisons = 0;
        heap_sort(a, BIG_COUNT);
        printf("  %-15s %9lld comparisons, %s\n", names[kind], comparisons,
               is_sorted(a, BIG_COUNT) ? "sorted correctly" : "NOT SORTED");
    }
    /* log2(n) rounded up: how many times n can be halved, which is how
     * many rows the heap has. */
    int rows = 0;
    while ((1 << rows) < BIG_COUNT) {
        rows++;
    }
    printf("Each is below 2 x n x log2(n) = %d, whatever the starting order.\n"
           "Quick sort with the last number as pivot needs about %lld on the sorted list.\n",
           2 * BIG_COUNT * rows, (long long)BIG_COUNT * (BIG_COUNT - 1) / 2);
}

int main(void)
{
    char line[200];
    int numbers[MAX_TYPED];

    srand((unsigned int)time(NULL));
    printf("Heap sort\n");
    while (1) {
        printf("\nType up to %d whole numbers from -9999 to 9999 on one line,\n", MAX_TYPED);
        read_line("press Enter for the big test, or type q to quit: ", line, sizeof line);
        if (line[0] == 'q' || line[0] == 'Q') {
            break;
        }
        if (line[0] == '\0') {
            big_test();
            continue;
        }
        int n = read_numbers(line, numbers, MAX_TYPED);
        if (n <= 0) {
            printf("  Please type 1 to %d whole numbers from -9999 to 9999, split by spaces.\n",
                   MAX_TYPED);
            continue;
        }
        show_steps = 1;
        comparisons = 0;
        print_list("\nStart:", numbers, n, n);
        printf("\nPart 1: build the heap\n");
        heap_sort(numbers, n);
        print_list("\nSorted:", numbers, n, n);
        printf("%lld comparison%s.\n", comparisons, comparisons == 1 ? "" : "s");
    }
    printf("Bye!\n");
    return 0;
}
