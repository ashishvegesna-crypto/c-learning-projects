/* Day 10: the determinant of a matrix, two ways
 *
 * The determinant is one number worked out from a square matrix. For
 * 2 x 2 it is a*d - b*c. A matrix with determinant 0 is "singular": its
 * rows are not independent, and it has no inverse.
 *
 * Way 1, cofactor expansion (recursion): go along the top row. For each
 * number, cross out its row and column to get a smaller matrix (the
 * minor), find the determinant of that, multiply, and add or subtract
 * with the signs + - + - ... along the row. It is easy to follow, but
 * a matrix of n rows calls itself n times for n - 1 rows, so the work
 * grows like n! (a 10 x 10 matrix already takes over 2 million
 * multiplications).
 *
 * Way 2, Gaussian elimination: use the row operation "subtract a
 * multiple of one row from another" (it does not change the determinant)
 * to turn the matrix into a triangle with zeros below the diagonal. The
 * determinant is then the product of the diagonal. Swapping two rows
 * changes the sign, so each swap flips it. The work grows only like n^3.
 * Rows are swapped so the biggest number in the column is the pivot,
 * which keeps rounding errors small.
 *
 * The program does both, checks that they agree, and counts the
 * multiplications each one needed.
 *
 * Shows: a struct holding a 2D array (copied when assigned), recursion
 *        that builds a smaller copy of the data, comparing decimal
 *        numbers with a small allowed difference instead of ==, and
 *        rand / srand with a seed.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit, rand, srand */
#include <string.h>   /* strchr, strcspn */
#include <time.h>     /* time */

#define MAX_N 10

/* The size of a number without its sign (so <math.h> is not needed). */
double absolute(double x)
{
    return x < 0.0 ? -x : x;
}

typedef struct {
    int n;
    double a[MAX_N][MAX_N];
} Matrix;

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

/* Ask for a whole number between min and max. Enter gives the default. */
int ask_whole(const char *question, int min, int max, int default_value)
{
    char line[100];
    int value;
    char extra;

    while (1) {
        read_line(question, line, sizeof line);
        if (line[0] == '\0') {
            return default_value;
        }
        if (sscanf(line, "%d %c", &value, &extra) == 1 && value >= min && value <= max) {
            return value;
        }
        printf("  Please type a whole number from %d to %d, or press Enter for %d.\n",
               min, max, default_value);
    }
}

/* Ask for one row of n numbers on a line. */
void ask_row(Matrix *m, int row)
{
    char line[300], question[40];
    while (1) {
        snprintf(question, sizeof question, "  Row %d: ", row + 1);
        read_line(question, line, sizeof line);
        const char *p = line;
        int got = 0;
        double value;
        int used;
        while (got < m->n && sscanf(p, "%lf%n", &value, &used) == 1) {
            m->a[row][got++] = value;
            p += used;
        }
        char extra;
        if (got == m->n && sscanf(p, " %c", &extra) != 1) {
            return;
        }
        printf("    Type exactly %d number%s.\n", m->n, m->n == 1 ? "" : "s");
    }
}

void print_matrix(const Matrix *m)
{
    for (int i = 0; i < m->n; i++) {
        printf("  |");
        for (int j = 0; j < m->n; j++) {
            printf(" %6g", m->a[i][j]);
        }
        printf(" |\n");
    }
}

/* The matrix without row `row` and column `col`. */
Matrix minor_of(const Matrix *m, int row, int col)
{
    Matrix r;
    r.n = m->n - 1;
    for (int i = 0, ri = 0; i < m->n; i++) {
        if (i == row) {
            continue;
        }
        for (int j = 0, rj = 0; j < m->n; j++) {
            if (j != col) {
                r.a[ri][rj++] = m->a[i][j];
            }
        }
        ri++;
    }
    return r;
}

/* Way 1: expand along the top row. */
double det_cofactor(const Matrix *m, long *multiplications)
{
    if (m->n == 1) {
        return m->a[0][0];
    }
    if (m->n == 2) {
        *multiplications += 2;
        return m->a[0][0] * m->a[1][1] - m->a[0][1] * m->a[1][0];
    }
    double sum = 0.0;
    for (int col = 0; col < m->n; col++) {
        if (m->a[0][col] == 0.0) {
            continue;                  /* a zero adds nothing */
        }
        Matrix smaller = minor_of(m, 0, col);
        double sign = col % 2 == 0 ? 1.0 : -1.0;
        (*multiplications)++;
        sum += sign * m->a[0][col] * det_cofactor(&smaller, multiplications);
    }
    return sum;
}

/* Way 2: turn the matrix into a triangle (m is a copy, so it may change). */
double det_elimination(Matrix m, long *multiplications)
{
    double det = 1.0;
    for (int col = 0; col < m.n; col++) {
        /* The row with the biggest number in this column becomes the pivot. */
        int pivot = col;
        for (int r = col + 1; r < m.n; r++) {
            if (absolute(m.a[r][col]) > absolute(m.a[pivot][col])) {
                pivot = r;
            }
        }
        if (absolute(m.a[pivot][col]) < 1e-12) {
            return 0.0;                /* a column of zeros: determinant 0 */
        }
        if (pivot != col) {
            for (int j = 0; j < m.n; j++) {
                double spare = m.a[col][j];
                m.a[col][j] = m.a[pivot][j];
                m.a[pivot][j] = spare;
            }
            det = -det;                /* a swap flips the sign */
        }
        for (int r = col + 1; r < m.n; r++) {
            double factor = m.a[r][col] / m.a[col][col];
            for (int j = col; j < m.n; j++) {
                m.a[r][j] -= factor * m.a[col][j];
                (*multiplications)++;
            }
        }
        det *= m.a[col][col];
        (*multiplications)++;
    }
    return det;
}

void compare(const Matrix *m)
{
    long mult_a = 0, mult_b = 0;
    double a = det_cofactor(m, &mult_a);
    double b = det_elimination(*m, &mult_b);

    printf("\n  Cofactor expansion:     %g   (multiplications: %ld)\n", a, mult_a);
    printf("  Gaussian elimination:   %g   (multiplications: %ld)\n", b, mult_b);
    double scale = absolute(a) > absolute(b) ? absolute(a) : absolute(b);
    if (absolute(a - b) <= 1e-9 * (scale > 1.0 ? scale : 1.0)) {
        printf("  The two agree.\n");
    } else {
        printf("  THE TWO DO NOT AGREE.\n");
    }
    if (absolute(b) < 1e-9) {
        printf("  The determinant is 0: this matrix is singular and has no inverse.\n");
    }
}

int main(void)
{
    Matrix m;

    printf("Determinant of a square matrix, two ways\n");
    while (1) {
        printf("\n1. Type a matrix (up to 5 x 5)\n2. A random matrix (up to %d x %d)\n"
               "3. A singular example\n0. Quit\n", MAX_N, MAX_N);
        int choice = ask_whole("Choice (Enter for 1): ", 0, 3, 1);
        if (choice == 0) {
            break;
        }
        if (choice == 1) {
            m.n = ask_whole("Size (1 to 5, Enter for 3): ", 1, 5, 3);
            printf("Type each row as %d number%s with spaces between them.\n", m.n, m.n == 1 ? "" : "s");
            for (int i = 0; i < m.n; i++) {
                ask_row(&m, i);
            }
        } else if (choice == 2) {
            m.n = ask_whole("Size (2 to 10, Enter for 6): ", 2, MAX_N, 6);
            int seed = ask_whole("Seed number (0 or Enter for a new matrix each time): ", 0, 999999, 0);
            if (seed == 0) {
                seed = 1 + (int)(time(NULL) % 999999);
            }
            printf("  Seed %d.\n", seed);
            srand((unsigned)seed);
            for (int i = 0; i < m.n; i++) {
                for (int j = 0; j < m.n; j++) {
                    m.a[i][j] = rand() % 19 - 9;      /* a whole number from -9 to 9 */
                }
            }
        } else {
            /* Each row of this matrix is the one above plus 3, so the rows
             * are not independent. */
            m.n = 4;
            for (int i = 0; i < 4; i++) {
                for (int j = 0; j < 4; j++) {
                    m.a[i][j] = 1 + j + 3 * i;
                }
            }
        }
        printf("\n");
        print_matrix(&m);
        compare(&m);
    }
    printf("Bye!\n");
    return 0;
}
