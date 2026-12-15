/* Day 4: sort a list of marks with bubble sort
 *
 * Bubble sort walks along the array and compares each pair of
 * neighbours. If they are in the wrong order, it swaps them. After
 * one full pass the smallest mark has "bubbled" to the end, so the
 * next pass can be one step shorter. If a pass makes no swaps, the
 * list is already sorted and we can stop early.
 *
 * Marks are sorted from highest to lowest and every pass is shown,
 * so you can watch it work.
 *
 * Shows: arrays, nested for loops, swapping with a temporary
 *        variable, and a flag to stop early.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */

#define MAX_MARKS 20

/* Ask for a whole number between min and max. Asks again on bad input. */
int ask_whole(const char *question, int min, int max)
{
    char line[100];
    int value;
    char extra;

    while (1) {
        printf("%s", question);
        if (fgets(line, sizeof line, stdin) == NULL) {
            printf("\nNo input. Stopping.\n");
            exit(1);
        }
        if (sscanf(line, "%d %c", &value, &extra) == 1
            && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a whole number from %d to %d.\n", min, max);
    }
}

void print_marks(const int marks[], int count)
{
    for (int i = 0; i < count; i++) {
        printf("%4d", marks[i]);
    }
    printf("\n");
}

/* Sort from highest to lowest and show the array after every pass. */
void bubble_sort(int marks[], int count)
{
    for (int pass = 1; pass < count; pass++) {
        int swapped = 0;

        /* After each pass, the last (pass - 1) places are already right. */
        for (int i = 0; i < count - pass; i++) {
            if (marks[i] < marks[i + 1]) {      /* wrong order: swap */
                int temp = marks[i];
                marks[i] = marks[i + 1];
                marks[i + 1] = temp;
                swapped = 1;
            }
        }

        printf("After pass %d:", pass);
        print_marks(marks, count);
        if (!swapped) {
            printf("No swaps in this pass, so the list is sorted.\n");
            break;
        }
    }
}

int main(void)
{
    int marks[MAX_MARKS];
    int count = ask_whole("How many marks (1-20): ", 1, MAX_MARKS);

    for (int i = 0; i < count; i++) {
        char question[40];
        snprintf(question, sizeof question, "Mark %d (0-100): ", i + 1);
        marks[i] = ask_whole(question, 0, 100);
    }

    printf("\nBefore:       ");
    print_marks(marks, count);
    printf("\n");
    bubble_sort(marks, count);

    printf("\nHighest to lowest:\n");
    for (int i = 0; i < count; i++) {
        printf("  %2d. %d\n", i + 1, marks[i]);
    }
    return 0;
}
