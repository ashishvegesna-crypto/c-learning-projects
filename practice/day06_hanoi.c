/* Day 6: Tower of Hanoi with recursion
 *
 * Move a pile of disks from peg A to peg C, one disk at a time, never
 * putting a bigger disk on a smaller one. To move n disks:
 *   1. move the n - 1 smaller disks out of the way,
 *   2. move the biggest disk,
 *   3. move the n - 1 smaller disks on top of it.
 * Steps 1 and 3 are the same problem with fewer disks: recursion.
 *
 * Shows: a function that calls itself, the stopping case (n == 0), and
 *        checking the move count against the formula 2^n - 1.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn */

#define MAX_DISKS 10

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

/* Prints the moves and returns how many there were. */
int move_disks(int n, char from, char to, char spare, int moves)
{
    if (n == 0) {
        return moves;              /* nothing to move: stop here */
    }
    moves = move_disks(n - 1, from, spare, to, moves);
    moves++;
    printf("%5d. Move disk %d from %c to %c\n", moves, n, from, to);
    return move_disks(n - 1, spare, to, from, moves);
}

int main(void)
{
    int disks = ask_whole("How many disks (1-10): ", 1, MAX_DISKS);

    printf("\n");
    int moves = move_disks(disks, 'A', 'C', 'B', 0);

    /* 1 << n is 2 multiplied by itself n times. */
    printf("\nDone in %d move%s. The formula 2^%d - 1 gives %d.\n",
           moves, moves == 1 ? "" : "s", disks, (1 << disks) - 1);
    return 0;
}
