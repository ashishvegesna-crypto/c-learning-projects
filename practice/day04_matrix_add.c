/* Day 4: add two small matrices
 *
 * A matrix is a table of numbers with rows and columns. You can add
 * two matrices only if they have the same size: add the numbers that
 * sit in the same row and column.
 *     | 1 2 |   | 5 6 |   |  6  8 |
 *     | 3 4 | + | 7 8 | = | 10 12 |
 *
 * Shows: 2D arrays, nested for loops, and passing a 2D array to a
 *        function (the number of columns must be written in the
 *        parameter).
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */

#define MAX_SIZE 5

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

/* Read every number of one matrix, row by row. */
void read_matrix(const char *name, int m[MAX_SIZE][MAX_SIZE], int rows, int cols)
{
    printf("\nMatrix %s:\n", name);
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            char question[50];
            snprintf(question, sizeof question, "  %s[%d][%d] (-1000 to 1000): ",
                     name, r + 1, c + 1);
            m[r][c] = ask_whole(question, -1000, 1000);
        }
    }
}

void print_matrix(const char *name, int m[MAX_SIZE][MAX_SIZE], int rows, int cols)
{
    printf("%s =\n", name);
    for (int r = 0; r < rows; r++) {
        printf("  |");
        for (int c = 0; c < cols; c++) {
            printf(" %6d", m[r][c]);
        }
        printf(" |\n");
    }
}

int main(void)
{
    int a[MAX_SIZE][MAX_SIZE], b[MAX_SIZE][MAX_SIZE], sum[MAX_SIZE][MAX_SIZE];

    int rows = ask_whole("Rows (1-5): ", 1, MAX_SIZE);
    int cols = ask_whole("Columns (1-5): ", 1, MAX_SIZE);

    read_matrix("A", a, rows, cols);
    read_matrix("B", b, rows, cols);

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            sum[r][c] = a[r][c] + b[r][c];
        }
    }

    printf("\n");
    print_matrix("A", a, rows, cols);
    print_matrix("B", b, rows, cols);
    print_matrix("A + B", sum, rows, cols);
    return 0;
}
