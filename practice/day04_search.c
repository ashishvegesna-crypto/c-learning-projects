/* Day 4: find a value in an array with linear search
 *
 * Linear search checks the items one by one from the start. It works
 * on any list, sorted or not. This program checks ALL the items, so it
 * finds every place the value appears and counts the matches.
 * (To find only the first match, you could add a break after the
 * printf inside the if.)
 *
 * Shows: arrays, a for loop, counting matches, and printing positions
 *        (people count from 1, C counts from 0).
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

    for (int i = 0; i < count; i++) {
        char question[40];
        snprintf(question, sizeof question, "Number %d (-1000 to 1000): ", i + 1);
        items[i] = ask_whole(question, -1000, 1000);
    }

    int target = ask_whole("\nValue to search for: ", -1000, 1000);

    /* Check every item. The array index starts at 0, so we print i + 1. */
    int found = 0;
    printf("\n");
    for (int i = 0; i < count; i++) {
        if (items[i] == target) {
            printf("Found %d at position %d\n", target, i + 1);
            found++;
        }
    }

    if (found == 0) {
        printf("%d is not in the list (checked all %d).\n", target, count);
    } else {
        printf("%d appears %d time%s in the list of %d.\n",
               target, found, found == 1 ? "" : "s", count);
    }
    return 0;
}
