/* Day 10: Sudoku solver with recursion and backtracking
 *
 * A Sudoku is a 9 x 9 grid split into nine 3 x 3 boxes. Every row, every
 * column and every box must hold the digits 1 to 9 once each. Some
 * squares are given, and the rest have to be filled in.
 *
 * The solver works like day08_n_queens.c: find an empty square, try each
 * digit that does not clash, and call itself to fill the rest. If the
 * rest cannot be filled, take the digit out again (backtrack) and try
 * the next one.
 *
 * Which empty square to try first makes a huge difference. The plain way
 * takes the first empty square from the top left. The smarter way looks
 * at every empty square and takes the one with the fewest digits left,
 * so a square with only one choice is filled at once and wrong guesses
 * are found sooner. The program runs both and counts their guesses.
 *
 * To know in a moment whether a digit clashes, it keeps three tables of
 * flags: row_has[r][d], col_has[c][d] and box_has[b][d], where the box
 * number is b = (r / 3) * 3 + c / 3.
 *
 * Shows: recursion and backtracking, 2D arrays of flags, a struct passed
 *        by pointer, and checking typed rows character by character.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit */
#include <string.h>   /* strchr, strcspn */
#include <ctype.h>    /* isdigit */

#define SIZE 9

typedef struct {
    int cell[SIZE][SIZE];            /* 0 means empty */
    int row_has[SIZE][SIZE + 1];     /* row_has[r][d] is 1 if digit d is in row r */
    int col_has[SIZE][SIZE + 1];
    int box_has[SIZE][SIZE + 1];
    long guesses;                    /* digits put into a square while solving */
} Sudoku;

/* An easy puzzle, and one that was made to be hard for people. */
const char *EASY[SIZE] = {
    "53..7....", "6..195...", ".98....6.",
    "8...6...3", "4..8.3..1", "7...2...6",
    ".6....28.", "...419..5", "....8..79",
};
const char *HARD[SIZE] = {
    "8........", "..36.....", ".7..9.2..",
    ".5...7...", "....457..", "...1...3.",
    "..1....68", "..85...1.", ".9....4..",
};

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

int box_of(int r, int c)
{
    return (r / 3) * 3 + c / 3;
}

int can_place(const Sudoku *s, int r, int c, int d)
{
    return !s->row_has[r][d] && !s->col_has[c][d] && !s->box_has[box_of(r, c)][d];
}

void place(Sudoku *s, int r, int c, int d)
{
    s->cell[r][c] = d;
    s->row_has[r][d] = 1;
    s->col_has[c][d] = 1;
    s->box_has[box_of(r, c)][d] = 1;
}

void take_out(Sudoku *s, int r, int c)
{
    int d = s->cell[r][c];
    s->cell[r][c] = 0;
    s->row_has[r][d] = 0;
    s->col_has[c][d] = 0;
    s->box_has[box_of(r, c)][d] = 0;
}

/* Fill a Sudoku from 9 rows of text ('1' to '9', and '.' or '0' for an
 * empty square). Returns 0 and says where if two given digits clash. */
int load(Sudoku *s, const char *rows[SIZE])
{
    memset(s, 0, sizeof *s);
    for (int r = 0; r < SIZE; r++) {
        for (int c = 0; c < SIZE; c++) {
            char ch = rows[r][c];
            if (ch >= '1' && ch <= '9') {
                int d = ch - '0';
                if (!can_place(s, r, c, d)) {
                    printf("  The %d in row %d, column %d is already in its row, column or box.\n",
                           d, r + 1, c + 1);
                    return 0;
                }
                place(s, r, c, d);
            }
        }
    }
    return 1;
}

void print_grid(const Sudoku *s)
{
    for (int r = 0; r < SIZE; r++) {
        if (r % 3 == 0) {
            printf("  +-------+-------+-------+\n");
        }
        for (int c = 0; c < SIZE; c++) {
            if (c == 0) {
                printf("  | ");
            } else if (c % 3 == 0) {
                printf("| ");
            }
            if (s->cell[r][c] == 0) {
                printf(". ");
            } else {
                printf("%d ", s->cell[r][c]);
            }
        }
        printf("|\n");
    }
    printf("  +-------+-------+-------+\n");
}

/* Plain order: the first empty square from the top left. */
int find_first_empty(const Sudoku *s, int *row, int *col)
{
    for (int r = 0; r < SIZE; r++) {
        for (int c = 0; c < SIZE; c++) {
            if (s->cell[r][c] == 0) {
                *row = r;
                *col = c;
                return 1;
            }
        }
    }
    return 0;
}

/* Smarter order: the empty square with the fewest digits that fit.
 * Returns the number of choices there (0 means a dead end), or 10 if
 * there are no empty squares left. */
int find_fewest_choices(const Sudoku *s, int *row, int *col)
{
    int best = 10;
    for (int r = 0; r < SIZE; r++) {
        for (int c = 0; c < SIZE; c++) {
            if (s->cell[r][c] != 0) {
                continue;
            }
            int choices = 0;
            for (int d = 1; d <= SIZE; d++) {
                choices += can_place(s, r, c, d);
            }
            if (choices < best) {
                best = choices;
                *row = r;
                *col = c;
                if (best == 0) {
                    return 0;     /* no need to look further */
                }
            }
        }
    }
    return best;
}

/* Count solutions, stopping once `limit` have been found. The first
 * solution found is copied into *answer. */
int solve(Sudoku *s, int smart, int limit, Sudoku *answer)
{
    int r = 0, c = 0;
    if (smart) {
        int choices = find_fewest_choices(s, &r, &c);
        if (choices == 10) {
            *answer = *s;          /* every square is full: a solution */
            return 1;
        }
        if (choices == 0) {
            return 0;
        }
    } else if (!find_first_empty(s, &r, &c)) {
        *answer = *s;
        return 1;
    }

    int found = 0;
    for (int d = 1; d <= SIZE && found < limit; d++) {
        if (can_place(s, r, c, d)) {
            place(s, r, c, d);
            s->guesses++;
            Sudoku spare;
            int more = solve(s, smart, limit - found, found == 0 ? answer : &spare);
            found += more;
            take_out(s, r, c);     /* backtrack: try the next digit */
        }
    }
    return found;
}

/* Ask for 9 rows. Spaces and | are ignored, so "53. .7. ..." works too. */
void type_puzzle(char rows[SIZE][SIZE + 1])
{
    char line[200], question[60];
    printf("Type 9 rows of 9 squares: digits 1 to 9, and . or 0 for an empty square.\n");
    for (int r = 0; r < SIZE; r++) {
        while (1) {
            snprintf(question, sizeof question, "  Row %d: ", r + 1);
            read_line(question, line, sizeof line);
            int n = 0, bad = 0;
            for (int i = 0; line[i] != '\0'; i++) {
                char ch = line[i];
                if (ch == ' ' || ch == '|') {
                    continue;
                }
                if (!isdigit((unsigned char)ch) && ch != '.') {
                    bad = 1;
                    break;
                }
                if (n < SIZE) {
                    rows[r][n] = ch == '0' ? '.' : ch;
                }
                n++;
            }
            if (!bad && n == SIZE) {
                rows[r][SIZE] = '\0';
                break;
            }
            if (bad) {
                printf("    Only digits, . and spaces please.\n");
            } else {
                printf("    That row has %d squares, not 9.\n", n);
            }
        }
    }
}

void run(const char *rows[SIZE])
{
    Sudoku s, answer;
    if (!load(&s, rows)) {
        return;
    }
    int given = 0;
    for (int r = 0; r < SIZE; r++) {
        for (int c = 0; c < SIZE; c++) {
            given += s.cell[r][c] != 0;
        }
    }
    printf("\nThe puzzle (%d squares given):\n", given);
    print_grid(&s);

    /* Look for up to 2 solutions, to know whether the answer is the only one. */
    Sudoku smart = s;
    int count = solve(&smart, 1, 2, &answer);
    if (count == 0) {
        printf("This puzzle has no solution.\n");
        return;
    }
    printf("\nSolved:\n");
    print_grid(&answer);
    if (count == 1) {
        printf("This is the only solution.\n");
    } else {
        printf("This puzzle has more than one solution; this is the first one found.\n");
    }

    /* Count the guesses each way needs to find the first solution. */
    Sudoku plain = s, fewest = s, spare;
    solve(&plain, 0, 1, &spare);
    solve(&fewest, 1, 1, &spare);
    printf("\nGuesses to find it:\n");
    printf("  first empty square from the top left: %ld\n", plain.guesses);
    printf("  square with the fewest choices left:  %ld\n", fewest.guesses);
}

int main(void)
{
    char typed[SIZE][SIZE + 1];
    const char *rows[SIZE];

    printf("Sudoku solver\n");
    while (1) {
        printf("\n1. An easy puzzle\n2. A hard puzzle\n3. Type your own\n0. Quit\n");
        int choice = ask_whole("Choice (Enter for 1): ", 0, 3, 1);
        if (choice == 0) {
            break;
        }
        if (choice == 3) {
            type_puzzle(typed);
            for (int r = 0; r < SIZE; r++) {
                rows[r] = typed[r];
            }
            run(rows);
        } else {
            run(choice == 1 ? EASY : HARD);
        }
    }
    printf("Bye!\n");
    return 0;
}
