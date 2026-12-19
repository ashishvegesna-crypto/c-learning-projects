/* Day 8: the N queens puzzle with backtracking
 *
 * Put N queens on an N x N chess board so that no two attack each other:
 * no two in the same row, column or diagonal. For the normal 8 x 8 board
 * there are 92 ways.
 *
 * Backtracking: put one queen in each row, starting at the top. In a row,
 * try each column that is still safe and go on to the next row (by calling
 * place() again). If a row has no safe column, go back to the row before
 * and move its queen on. That "go back and try the next choice" is the
 * same idea as day07_permutations.c.
 *
 * Checking whether a square is safe does not need a loop: three arrays of
 * flags remember which columns and diagonals already have a queen. On one
 * diagonal row + column is always the same, and on the other diagonal
 * row - column is always the same.
 *
 * Shows: recursion with backtracking, arrays of flags indexed by a
 *        formula, and counting work with a struct passed by pointer.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn */

#define MAX_N 12
#define MAX_SHOWN 100   /* print at most this many boards */

typedef struct {
    int n;
    int queen_column[MAX_N];          /* queen_column[row] = its column */
    int column_used[MAX_N];
    int down_used[2 * MAX_N - 1];     /* index row + column */
    int up_used[2 * MAX_N - 1];       /* index row - column + n - 1 */
    long long solutions;
    long long tries;                  /* how many times a queen was put down */
    int show_all;
} Board;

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

void print_board(const Board *b)
{
    printf("   ");
    for (int col = 0; col < b->n; col++) {
        printf(" %c", 'a' + col);
    }
    printf("\n");
    for (int row = 0; row < b->n; row++) {
        printf("%2d ", b->n - row);          /* chess numbers rows from the bottom */
        for (int col = 0; col < b->n; col++) {
            printf(" %c", b->queen_column[row] == col ? 'Q' : '.');
        }
        printf("\n");
    }
}

/* Put queens in rows row .. n-1, trying every safe column. */
void place(Board *b, int row)
{
    if (row == b->n) {                       /* every row has a queen */
        b->solutions++;
        if (b->solutions == 1 || (b->show_all && b->solutions <= MAX_SHOWN)) {
            printf("\nSolution %lld:\n", b->solutions);
            print_board(b);
        }
        return;
    }

    for (int col = 0; col < b->n; col++) {
        int down = row + col;
        int up = row - col + b->n - 1;
        if (b->column_used[col] || b->down_used[down] || b->up_used[up]) {
            continue;                        /* attacked: try the next column */
        }
        /* Put the queen down ... */
        b->tries++;
        b->queen_column[row] = col;
        b->column_used[col] = b->down_used[down] = b->up_used[up] = 1;

        place(b, row + 1);

        /* ... and pick it up again, so the next column can be tried. */
        b->column_used[col] = b->down_used[down] = b->up_used[up] = 0;
    }
}

void solve(int n, int show_all)
{
    Board b;
    memset(&b, 0, sizeof b);                 /* every flag and count starts at 0 */
    b.n = n;
    b.show_all = show_all;

    place(&b, 0);

    if (b.solutions == 0) {
        printf("\nThere is no way to place %d queens on a %d x %d board.\n", n, n, n);
    } else {
        if (show_all && b.solutions > MAX_SHOWN) {
            printf("\n(Only the first %d boards were printed.)\n", MAX_SHOWN);
        }
        printf("\n%d queen%s on a %d x %d board: %lld solution%s.\n",
               n, n == 1 ? "" : "s", n, n, b.solutions, b.solutions == 1 ? "" : "s");
    }
    printf("A queen was put down %lld time%s before every way was tried.\n",
           b.tries, b.tries == 1 ? "" : "s");
}

int main(void)
{
    char question[80];

    printf("The N queens puzzle: no two queens may share a row, column or diagonal.\n");
    while (1) {
        snprintf(question, sizeof question,
                 "\nBoard size (1 to %d, Enter for 8, 0 to quit): ", MAX_N);
        int n = ask_whole(question, 0, MAX_N, 8);
        if (n == 0) {
            break;
        }
        int show_all = ask_whole("Print every solution? (1 = yes, Enter = no): ", 0, 1, 0);
        solve(n, show_all);
    }
    printf("Bye!\n");
    return 0;
}
