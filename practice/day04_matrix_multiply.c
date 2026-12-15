/* Day 4: multiply two matrices
 *
 * To multiply A (rows x inner) by B (inner x cols), each cell of the
 * answer is a row of A times a column of B:
 *     C[i][j] = A[i][0]*B[0][j] + A[i][1]*B[1][j] + ...
 * The number of columns of A must equal the number of rows of B.
 *
 * Shows: three nested for loops, 2D arrays, and a running total.
 *        (day04_matrix_add.c uses only two loops.)
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */

#define MAX 4

/* Ask for a whole number between min and max. Asks again if the
 * input is not a whole number, has extra text, or is out of range. */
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

/* Read a rows x cols matrix, one number at a time. */
void read_matrix(const char *name, int m[MAX][MAX], int rows, int cols)
{
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            char question[40];
            sprintf(question, "  %s[%d][%d] = ", name, i + 1, j + 1);
            m[i][j] = ask_whole(question, -1000, 1000);
        }
    }
}

void print_matrix(const char *name, int m[MAX][MAX], int rows, int cols)
{
    printf("%s =\n", name);
    for (int i = 0; i < rows; i++) {
        printf("  ");
        for (int j = 0; j < cols; j++) {
            printf("%8d", m[i][j]);
        }
        printf("\n");
    }
}

int main(void)
{
    int a[MAX][MAX], b[MAX][MAX], c[MAX][MAX];

    printf("Matrix A and matrix B can be up to %d x %d.\n", MAX, MAX);
    int rows = ask_whole("Rows of A (1-4): ", 1, MAX);
    int inner = ask_whole("Columns of A = rows of B (1-4): ", 1, MAX);
    int cols = ask_whole("Columns of B (1-4): ", 1, MAX);

    printf("\nType the numbers of A (-1000 to 1000):\n");
    read_matrix("A", a, rows, inner);
    printf("\nType the numbers of B (-1000 to 1000):\n");
    read_matrix("B", b, inner, cols);

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            int total = 0;                    /* row i of A times column j of B */
            for (int k = 0; k < inner; k++) {
                total += a[i][k] * b[k][j];
            }
            c[i][j] = total;
        }
    }

    printf("\n");
    print_matrix("A", a, rows, inner);
    print_matrix("B", b, inner, cols);
    print_matrix("A x B", c, rows, cols);
    return 0;
}
