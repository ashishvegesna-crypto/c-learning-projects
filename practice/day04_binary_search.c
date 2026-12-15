/* Day 4: binary search in a sorted list
 *
 * Linear search (day04_search.c) may check every item. If the list is
 * SORTED, binary search is much faster: look at the middle item.
 *   - If it is the value, done.
 *   - If the value is smaller, throw away the right half.
 *   - If the value is bigger, throw away the left half.
 * Repeat on what is left. Each step halves the list, so even
 * 1000 numbers need at most 10 steps.
 *
 * You must type the numbers from smallest to largest. Every step is
 * shown so you can follow it.
 *
 * Shows: a while loop with two positions (low and high), integer
 *        division for the middle, and a sorted-input check.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */

#define MAX_ITEMS 20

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

int main(void)
{
    int items[MAX_ITEMS];
    int count = ask_whole("How many numbers (1-20): ", 1, MAX_ITEMS);

    /* Each number must be at least as big as the one before it. */
    for (int i = 0; i < count; i++) {
        char question[60];
        int low_limit = (i == 0) ? -1000 : items[i - 1];
        snprintf(question, sizeof question, "Number %d (%d to 1000): ",
                 i + 1, low_limit);
        items[i] = ask_whole(question, low_limit, 1000);
    }

    int target = ask_whole("\nValue to search for: ", -1000, 1000);

    int low = 0;
    int high = count - 1;
    int steps = 0;
    int position = -1;

    while (low <= high) {
        int middle = low + (high - low) / 2;   /* avoids overflow on huge arrays */
        steps++;
        printf("Step %d: looking at positions %d to %d, middle is position %d (value %d)\n",
               steps, low + 1, high + 1, middle + 1, items[middle]);

        if (items[middle] == target) {
            position = middle;
            break;
        } else if (items[middle] < target) {
            low = middle + 1;                  /* keep the right half */
        } else {
            high = middle - 1;                 /* keep the left half  */
        }
    }

    printf("\n");
    if (position >= 0) {
        printf("Found %d at position %d after %d step%s.\n",
               target, position + 1, steps, steps == 1 ? "" : "s");
    } else {
        printf("%d is not in the list (%d step%s).\n",
               target, steps, steps == 1 ? "" : "s");
    }
    return 0;
}
