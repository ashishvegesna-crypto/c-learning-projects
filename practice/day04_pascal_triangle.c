/* Day 4: Pascal's triangle
 *
 * Each row starts and ends with 1. Every other number is the sum of
 * the two numbers just above it:
 *            1
 *          1   1
 *        1   2   1
 *      1   3   3   1
 *
 * We store the rows in a 2D array and fill each row from the one
 * before it. With 15 rows the biggest number is 3432, which fits
 * easily in an int.
 *
 * Shows: a 2D array, nested for loops, and printing with %*s to
 *        centre the triangle.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */

#define MAX_ROWS 15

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
    int triangle[MAX_ROWS][MAX_ROWS] = {{0}};
    int rows = ask_whole("How many rows (1-15): ", 1, MAX_ROWS);

    for (int r = 0; r < rows; r++) {
        triangle[r][0] = 1;
        triangle[r][r] = 1;
        for (int c = 1; c < r; c++) {
            triangle[r][c] = triangle[r - 1][c - 1] + triangle[r - 1][c];
        }
    }

    /* Every number gets 6 characters (the biggest, 3432, has 4 digits),
     * so each row moves 3 spaces to the right of the row below it. */
    printf("\n");
    for (int r = 0; r < rows; r++) {
        printf("%*s", (rows - 1 - r) * 3, "");
        for (int c = 0; c <= r; c++) {
            printf("%6d", triangle[r][c]);
        }
        printf("\n");
    }
    return 0;
}
