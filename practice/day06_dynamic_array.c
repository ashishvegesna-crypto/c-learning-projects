/* Day 6: an array that grows, using malloc and realloc
 *
 * A normal array has a fixed size. Here the list starts with room for
 * 2 numbers, and the room is doubled with realloc whenever it is full.
 *
 * Shows: malloc, realloc, free, checking for NULL, and keeping the old
 *        pointer until realloc has succeeded.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn */

#define START_ROOM 2
#define MAX_NUMBERS 1000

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

int main(void)
{
    int room = START_ROOM;         /* how many numbers fit */
    int count = 0;                 /* how many are stored */
    int *numbers = malloc(room * sizeof *numbers);

    if (numbers == NULL) {
        printf("Not enough memory.\n");
        return 1;
    }

    printf("Type whole numbers from -9999 to 9999. Type 0 to finish.\n");
    while (count < MAX_NUMBERS) {
        int value = ask_whole("Number: ", -9999, 9999);
        if (value == 0) {
            break;
        }
        if (count == room) {
            /* If realloc fails, "numbers" is still valid, so use a new name. */
            int *bigger = realloc(numbers, 2 * room * sizeof *numbers);
            if (bigger == NULL) {
                printf("Not enough memory.\n");
                free(numbers);
                return 1;
            }
            numbers = bigger;
            printf("  The list was full: room grew from %d to %d.\n", room, 2 * room);
            room = 2 * room;
        }
        numbers[count] = value;
        count++;
    }

    if (count == 0) {
        printf("\nThe list is empty.\n");
    } else {
        int sum = 0;
        printf("\nThe list:");
        for (int i = 0; i < count; i++) {
            printf(" %d", numbers[i]);
            sum += numbers[i];
        }
        printf("\n%d stored, room for %d, sum %d, average %.2f\n",
               count, room, sum, (double)sum / count);
    }

    free(numbers);                 /* every malloc needs one free */
    return 0;
}
