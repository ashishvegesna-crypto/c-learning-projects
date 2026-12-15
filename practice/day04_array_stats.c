/* Day 4: statistics of a list of numbers
 *
 * Finds the smallest, largest, mean (average), median (the middle
 * value when sorted) and mode (the value that appears most often).
 *
 * Shows: arrays, sorting a COPY so the original order is kept,
 *        and counting equal values in a sorted list.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */

#define MAX_NUMBERS 20

/* Ask for a whole number between min and max. */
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

/* Simple bubble sort, smallest first (see day04_sort_marks.c). */
void sort_up(int list[], int n)
{
    for (int pass = 0; pass < n - 1; pass++) {
        for (int i = 0; i < n - 1 - pass; i++) {
            if (list[i] > list[i + 1]) {
                int temp = list[i];
                list[i] = list[i + 1];
                list[i + 1] = temp;
            }
        }
    }
}

int main(void)
{
    int numbers[MAX_NUMBERS];
    int sorted[MAX_NUMBERS];

    int n = ask_whole("How many numbers (1-20): ", 1, MAX_NUMBERS);
    for (int i = 0; i < n; i++) {
        char question[40];
        sprintf(question, "  Number %d: ", i + 1);
        numbers[i] = ask_whole(question, -100000, 100000);
        sorted[i] = numbers[i];                 /* work on a copy */
    }
    sort_up(sorted, n);

    long long total = 0;
    for (int i = 0; i < n; i++) {
        total += numbers[i];
    }

    /* Median: the middle one, or the average of the two middle ones. */
    double median;
    if (n % 2 == 1) {
        median = sorted[n / 2];
    } else {
        median = (sorted[n / 2 - 1] + sorted[n / 2]) / 2.0;
    }

    /* Mode: in a sorted list equal values sit together, so count each run. */
    int mode = sorted[0];
    int best = 0;
    int run = 0;
    for (int i = 0; i < n; i++) {
        if (i > 0 && sorted[i] == sorted[i - 1]) {
            run++;
        } else {
            run = 1;
        }
        if (run > best) {          /* '>' keeps the smallest value on a tie */
            best = run;
            mode = sorted[i];
        }
    }

    printf("\nSmallest: %d\n", sorted[0]);
    printf("Largest:  %d\n", sorted[n - 1]);
    printf("Sum:      %lld\n", total);
    printf("Mean:     %.2f\n", (double)total / n);
    printf("Median:   %.1f\n", median);
    if (best == 1) {
        printf("Mode:     none (every number appears once)\n");
    } else {
        printf("Mode:     %d (appears %d times)\n", mode, best);
    }
    return 0;
}
