/* Day 6: selection sort and insertion sort, side by side
 *
 * Selection sort: find the smallest number left and put it next.
 * Insertion sort: take the next number and slide it back into place,
 *                 like sorting cards in your hand.
 * Both sort the same list, and the program counts the comparisons.
 * (Bubble sort is in day04_sort_marks.c.)
 *
 * Shows: two more sorting methods, and why insertion sort is quick on a
 *        list that is already nearly sorted.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn */

#define MAX_ITEMS 12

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

void show(const int list[], int count)
{
    for (int i = 0; i < count; i++) {
        printf(" %d", list[i]);
    }
    printf("\n");
}

/* Both functions return how many comparisons they made. */
int selection_sort(int list[], int count)
{
    int comparisons = 0;
    for (int i = 0; i < count - 1; i++) {
        int smallest = i;
        for (int j = i + 1; j < count; j++) {
            comparisons++;
            if (list[j] < list[smallest]) {
                smallest = j;
            }
        }
        int temp = list[i];
        list[i] = list[smallest];
        list[smallest] = temp;
        printf("  step %2d:", i + 1);
        show(list, count);
    }
    return comparisons;
}

int insertion_sort(int list[], int count)
{
    int comparisons = 0;
    for (int i = 1; i < count; i++) {
        int value = list[i];
        int j = i - 1;
        while (j >= 0) {
            comparisons++;
            if (list[j] <= value) {
                break;             /* found the right place */
            }
            list[j + 1] = list[j];
            j--;
        }
        list[j + 1] = value;
        printf("  step %2d:", i);
        show(list, count);
    }
    return comparisons;
}

int main(void)
{
    int first[MAX_ITEMS], second[MAX_ITEMS];
    int count = ask_whole("How many numbers (2-12): ", 2, MAX_ITEMS);

    for (int i = 0; i < count; i++) {
        char question[50];
        snprintf(question, sizeof question, "Number %d (-999 to 999): ", i + 1);
        first[i] = ask_whole(question, -999, 999);
        second[i] = first[i];      /* each method sorts its own copy */
    }

    printf("\nSelection sort\n");
    int a = selection_sort(first, count);
    printf("\nInsertion sort\n");
    int b = insertion_sort(second, count);

    printf("\nSorted:");
    show(first, count);
    printf("Comparisons: selection sort %d, insertion sort %d\n", a, b);
    return 0;
}
