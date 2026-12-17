/* Day 6: transpose of a matrix, and is it symmetric?
 *
 * The transpose swaps rows and columns: the number at row r, column c
 * moves to row c, column r. A square matrix that equals its own
 * transpose is called symmetric.
 *
 * Shows: 2D arrays, swapping the two indexes, and passing a 2D array to
 *        a function.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn */

#define MAX_SIZE 5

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

void show(const char *title, int m[MAX_SIZE][MAX_SIZE], int rows, int cols)
{
    printf("\n%s (%d x %d)\n", title, rows, cols);
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            printf("%6d", m[r][c]);
        }
        printf("\n");
    }
}

int main(void)
{
    int m[MAX_SIZE][MAX_SIZE], t[MAX_SIZE][MAX_SIZE];
    int rows = ask_whole("Rows (1-5): ", 1, MAX_SIZE);
    int cols = ask_whole("Columns (1-5): ", 1, MAX_SIZE);

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            char question[60];
            snprintf(question, sizeof question, "Row %d, column %d (-999 to 999): ", r + 1, c + 1);
            m[r][c] = ask_whole(question, -999, 999);
            t[c][r] = m[r][c];     /* the indexes are swapped */
        }
    }

    show("Matrix", m, rows, cols);
    show("Transpose", t, cols, rows);

    if (rows != cols) {
        printf("\nOnly a square matrix can be symmetric.\n");
        return 0;
    }

    int symmetric = 1;
    int diagonal = 0;
    for (int r = 0; r < rows; r++) {
        diagonal += m[r][r];
        for (int c = 0; c < cols; c++) {
            if (m[r][c] != t[r][c]) {
                symmetric = 0;
            }
        }
    }
    printf("\nThe matrix is %ssymmetric.\n", symmetric ? "" : "not ");
    printf("Sum of the main diagonal: %d\n", diagonal);
    return 0;
}
