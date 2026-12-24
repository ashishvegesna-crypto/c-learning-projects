/* Day 13: magic squares
 *
 * A magic square of size n holds the numbers 1 to n x n once each, and
 * every row, every column and both diagonals add up to the same sum,
 * the magic constant n (n x n + 1) / 2. For n = 3 that is 15:
 *
 *      8  1  6
 *      3  5  7
 *      4  9  2
 *
 * There is a magic square for every n except 2, but three different
 * ways are needed to make one:
 *
 *   n odd (3, 5, 7 ...): the Siamese way. Put 1 in the middle of the top
 *   row, then always move one up and one right (wrapping round the
 *   edges with %). If that square is taken, move one down instead.
 *
 *   n a multiple of 4 (4, 8, 12 ...): write 1 to n x n in order, then
 *   in every 4 x 4 block change the numbers on its two diagonals from
 *   v to n x n + 1 - v.
 *
 *   n even but not a multiple of 4 (6, 10, 14 ...): Strachey's way.
 *   Make an odd square A of size m = n / 2 and use it four times:
 *   A top left, A + 3m^2 bottom left, A + 2m^2 top right and A + m^2
 *   bottom right. The rows and columns of the right side are already
 *   equal, but the left side is not, so k = (n - 2) / 4 columns are
 *   swapped between the top and bottom quarters on the left (moved one
 *   place in for the middle row) and k - 1 columns on the right.
 *
 * Every square made is checked, and you can type a square of your own
 * to check it (choice 2).
 *
 * Shows: 2D arrays, % to wrap round, nested loops, a function that
 *        checks every rule and says which one fails, and splitting a
 *        problem into cases.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn, strcmp */

#define MAX_N 20

typedef int Square[MAX_N][MAX_N];

/* The odd square of size m, starting at row r0, column c0 of sq, with
 * add added to every number. */
void siamese(Square sq, int m, int r0, int c0, int add)
{
    for (int r = 0; r < m; r++) {
        for (int c = 0; c < m; c++) {
            sq[r0 + r][c0 + c] = 0;
        }
    }
    int r = 0, c = m / 2;
    for (int v = 1; v <= m * m; v++) {
        sq[r0 + r][c0 + c] = v + add;
        int up = (r - 1 + m) % m;
        int right = (c + 1) % m;
        if (sq[r0 + up][c0 + right] != 0) {
            r = (r + 1) % m;          /* taken: move down instead */
        } else {
            r = up;
            c = right;
        }
    }
}

void multiple_of_four(Square sq, int n)
{
    for (int r = 0; r < n; r++) {
        for (int c = 0; c < n; c++) {
            int v = r * n + c + 1;
            int on_diagonal = (r % 4 == c % 4) || (r % 4 + c % 4 == 3);
            sq[r][c] = on_diagonal ? n * n + 1 - v : v;
        }
    }
}

void swap(int *a, int *b)
{
    int t = *a;
    *a = *b;
    *b = t;
}

void strachey(Square sq, int n)
{
    int m = n / 2;
    int k = (n - 2) / 4;
    siamese(sq, m, 0, 0, 0);               /* A          top left     */
    siamese(sq, m, m, m, m * m);           /* A + m^2    bottom right */
    siamese(sq, m, 0, m, 2 * m * m);       /* A + 2m^2   top right    */
    siamese(sq, m, m, 0, 3 * m * m);       /* A + 3m^2   bottom left  */

    for (int r = 0; r < m; r++) {
        /* left side: the first k columns, but in the middle row the
         * k columns starting one place in */
        int start = (r == m / 2) ? 1 : 0;
        for (int c = start; c < start + k; c++) {
            swap(&sq[r][c], &sq[r + m][c]);
        }
        /* right side: the last k - 1 columns */
        for (int c = n - k + 1; c < n; c++) {
            swap(&sq[r][c], &sq[r + m][c]);
        }
    }
}

/* Returns 0 if n is 2 (there is no such square). */
int make_square(Square sq, int n)
{
    if (n == 2) {
        return 0;
    }
    if (n % 2 == 1) {
        siamese(sq, n, 0, 0, 0);
    } else if (n % 4 == 0) {
        multiple_of_four(sq, n);
    } else {
        strachey(sq, n);
    }
    return 1;
}

/* Checks every rule. Prints what is wrong when show is 1.
 * Returns 1 if the square is magic. */
int is_magic(Square sq, int n, int show)
{
    int target = n * (n * n + 1) / 2;
    int ok = 1;
    int used[MAX_N * MAX_N + 1] = {0};

    for (int r = 0; r < n; r++) {
        for (int c = 0; c < n; c++) {
            int v = sq[r][c];
            if (v < 1 || v > n * n) {
                if (show) {
                    printf("  %d (row %d, column %d) is not from 1 to %d.\n", v, r + 1, c + 1, n * n);
                }
                ok = 0;
            } else if (++used[v] >= 2) {
                if (show && used[v] == 2) {     /* say it once for each number */
                    printf("  %d is used more than once.\n", v);
                }
                ok = 0;
            }
        }
    }
    int d1 = 0, d2 = 0;
    for (int i = 0; i < n; i++) {
        int row = 0, col = 0;
        for (int j = 0; j < n; j++) {
            row += sq[i][j];
            col += sq[j][i];
        }
        if (row != target) {
            if (show) {
                printf("  Row %d adds up to %d, not %d.\n", i + 1, row, target);
            }
            ok = 0;
        }
        if (col != target) {
            if (show) {
                printf("  Column %d adds up to %d, not %d.\n", i + 1, col, target);
            }
            ok = 0;
        }
        d1 += sq[i][i];
        d2 += sq[i][n - 1 - i];
    }
    if (d1 != target) {
        if (show) {
            printf("  The diagonal from the top left adds up to %d, not %d.\n", d1, target);
        }
        ok = 0;
    }
    if (d2 != target) {
        if (show) {
            printf("  The diagonal from the top right adds up to %d, not %d.\n", d2, target);
        }
        ok = 0;
    }
    return ok;
}

void print_square(Square sq, int n)
{
    int width = n * n >= 100 ? 4 : 3;
    for (int r = 0; r < n; r++) {
        printf("  ");
        for (int c = 0; c < n; c++) {
            printf("%*d", width, sq[r][c]);
        }
        printf("\n");
    }
}

/* ---------- input ---------- */

void read_line(const char *question, char *line, int size)
{
    printf("%s", question);
    if (fgets(line, size, stdin) == NULL) {
        printf("\nNo input. Stopping.\n");
        exit(0);
    }
    if (strchr(line, '\n') == NULL) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }
    line[strcspn(line, "\r\n")] = '\0';
}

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

/* Reads exactly n whole numbers from one line. Returns 1 if it worked. */
int read_row(const char *line, int row[], int n)
{
    const char *p = line;
    for (int i = 0; i < n; i++) {
        int used;
        if (sscanf(p, "%d%n", &row[i], &used) != 1) {
            return 0;
        }
        p += used;
    }
    char extra;
    return sscanf(p, " %c", &extra) != 1;
}

/* ---------- the choices ---------- */

void make_choice(void)
{
    Square sq;
    int n = ask_whole("\nSize n (1 to 20, Enter for 6): ", 1, MAX_N, 6);
    if (!make_square(sq, n)) {
        printf("  There is no magic square of size 2: try it, the two numbers in the\n");
        printf("  top row would have to add up to the same as each column, so they\n");
        printf("  would have to be equal.\n");
        return;
    }
    const char *how = n % 2 == 1 ? "the Siamese way"
                    : n % 4 == 0 ? "the multiple-of-4 way" : "Strachey's way";
    printf("\n  Size %d, made %s. Every line adds up to %d:\n\n", n, how, n * (n * n + 1) / 2);
    print_square(sq, n);
    printf("\n  Check: %s\n", is_magic(sq, n, 1) ? "it is magic." : "it is NOT magic.");
}

void check_choice(void)
{
    Square sq;
    int n = ask_whole("\nSize of your square (1 to 10, Enter for 3): ", 1, 10, 3);
    printf("Type %d row%s of %d number%s (Enter for a row of the example 2 7 6 / 9 5 1 / 4 3 8,\n",
           n, n == 1 ? "" : "s", n, n == 1 ? "" : "s");
    printf("which only works when the size is 3):\n");
    static const int example[3][3] = {{2, 7, 6}, {9, 5, 1}, {4, 3, 8}};
    for (int r = 0; r < n; r++) {
        char line[300], question[30];
        snprintf(question, sizeof question, "  Row %d: ", r + 1);
        while (1) {
            read_line(question, line, sizeof line);
            if (line[0] == '\0' && n == 3) {
                for (int c = 0; c < 3; c++) {
                    sq[r][c] = example[r][c];
                }
                break;
            }
            if (read_row(line, sq[r], n)) {
                break;
            }
            printf("  Please type exactly %d whole numbers split by spaces.\n", n);
        }
    }
    printf("\n");
    print_square(sq, n);
    printf("\n");
    if (is_magic(sq, n, 1)) {
        printf("  Yes, it is a magic square: every line adds up to %d.\n", n * (n * n + 1) / 2);
    } else {
        printf("  So it is not a magic square.\n");
    }
}

void check_all(void)
{
    Square sq;
    int good = 0;
    printf("\n");
    for (int n = 1; n <= MAX_N; n++) {
        if (!make_square(sq, n)) {
            printf("  n = %2d: none (as expected)\n", n);
            continue;
        }
        int ok = is_magic(sq, n, 0);
        printf("  n = %2d: constant %5d, %s\n", n, n * (n * n + 1) / 2, ok ? "magic" : "NOT magic");
        good += ok;
    }
    printf("  %d of the 19 sizes made a magic square.\n", good);
}

int main(void)
{
    char line[100];
    printf("Magic squares\n");
    while (1) {
        printf("\n1. Make a magic square\n");
        printf("2. Check a square you type\n");
        printf("3. Make and check every size from 1 to 20\n");
        printf("4. Quit\n");
        read_line("Choice (Enter for 1): ", line, sizeof line);
        if (line[0] == '\0' || strcmp(line, "1") == 0) {
            make_choice();
        } else if (strcmp(line, "2") == 0) {
            check_choice();
        } else if (strcmp(line, "3") == 0) {
            check_all();
        } else if (strcmp(line, "4") == 0 || strcmp(line, "q") == 0) {
            printf("Bye.\n");
            return 0;
        } else {
            printf("  Please type 1, 2, 3 or 4.\n");
        }
    }
}
