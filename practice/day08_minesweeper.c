/* Day 8: Minesweeper in the terminal, with a recursive flood fill
 *
 * The board is 9 x 9 squares with 10 hidden mines. Open a square by typing
 * its row and column (for example  3 7 ). If it is a mine, you lose. If
 * not, it shows how many of its 8 neighbours are mines. Use those numbers
 * to work out where the mines are, and open every safe square to win.
 * Type  f 3 7  to put a flag on a square you think is a mine (the same
 * again takes the flag away). A flagged square cannot be opened by mistake.
 *
 * The interesting part is opening a square with 0 mines around it: then
 * all its neighbours are safe, so the program opens them too, and any of
 * those with 0 opens its own neighbours, and so on. This is a "flood
 * fill", written with recursion: open() calls open() for each neighbour.
 * It stops because a square that is already open is never opened again.
 *
 * The mines are placed after your first move, away from that square, so
 * the first square you open is never a mine. The seed number is shown at
 * the start: type it again next time with the same first move to get the
 * same mines.
 *
 * Shows: 2D arrays, recursion, nested loops over neighbours with a check
 *        that we stay on the board, rand / srand, and sscanf to read a move.
 */

#include <stdio.h>
#include <stdlib.h>   /* rand, srand, exit */
#include <string.h>   /* strchr, strcspn */
#include <time.h>     /* time */

#define SIZE 9
#define MINES 10

typedef struct {
    int mine[SIZE][SIZE];     /* 1 if there is a mine */
    int count[SIZE][SIZE];    /* how many neighbours are mines */
    int open[SIZE][SIZE];     /* 1 once the square is opened */
    int flag[SIZE][SIZE];     /* 1 if the player put a flag here */
    int opened;               /* how many squares are open */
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

int on_board(int r, int c)
{
    return r >= 0 && r < SIZE && c >= 0 && c < SIZE;
}

/* Put the mines anywhere except on (safe_r, safe_c) and its neighbours,
 * then count the mines around every square. */
void place_mines(Board *b, int safe_r, int safe_c)
{
    int placed = 0;
    while (placed < MINES) {
        int r = rand() % SIZE;
        int c = rand() % SIZE;
        int near_first = abs(r - safe_r) <= 1 && abs(c - safe_c) <= 1;
        if (!b->mine[r][c] && !near_first) {
            b->mine[r][c] = 1;
            placed++;
        }
    }
    for (int r = 0; r < SIZE; r++) {
        for (int c = 0; c < SIZE; c++) {
            int n = 0;
            for (int dr = -1; dr <= 1; dr++) {
                for (int dc = -1; dc <= 1; dc++) {
                    if ((dr != 0 || dc != 0) && on_board(r + dr, c + dc)) {
                        n += b->mine[r + dr][c + dc];
                    }
                }
            }
            b->count[r][c] = n;
        }
    }
}

/* Open one square. If it has no mines around it, open all its neighbours
 * too: this is the recursive flood fill. */
void open_square(Board *b, int r, int c)
{
    if (!on_board(r, c) || b->open[r][c] || b->flag[r][c] || b->mine[r][c]) {
        return;                       /* the ways the recursion stops */
    }
    b->open[r][c] = 1;
    b->opened++;
    if (b->count[r][c] == 0) {
        for (int dr = -1; dr <= 1; dr++) {
            for (int dc = -1; dc <= 1; dc++) {
                open_square(b, r + dr, c + dc);   /* (r, c) itself is already open */
            }
        }
    }
}

/* Draw the board. show_all also shows every mine (at the end of a game). */
void draw(const Board *b, int show_all)
{
    printf("\n    ");
    for (int c = 0; c < SIZE; c++) {
        printf(" %d", c + 1);
    }
    printf("\n    ");
    for (int c = 0; c < SIZE; c++) {
        printf("--");
    }
    printf("\n");
    for (int r = 0; r < SIZE; r++) {
        printf(" %d |", r + 1);
        for (int c = 0; c < SIZE; c++) {
            char ch;
            if (show_all && b->mine[r][c]) {
                ch = b->flag[r][c] ? 'F' : '*';
            } else if (show_all && b->flag[r][c]) {
                ch = 'x';                 /* a flag on a square with no mine */
            } else if (b->flag[r][c]) {
                ch = 'F';
            } else if (!b->open[r][c]) {
                ch = '#';
            } else if (b->count[r][c] == 0) {
                ch = '.';
            } else {
                ch = (char)('0' + b->count[r][c]);
            }
            printf(" %c", ch);
        }
        printf("\n");
    }
}

int count_flags(const Board *b)
{
    int n = 0;
    for (int r = 0; r < SIZE; r++) {
        for (int c = 0; c < SIZE; c++) {
            n += b->flag[r][c];
        }
    }
    return n;
}

/* Play one game. Returns 1 for a win and 0 for a loss. */
int play(void)
{
    Board b = {0};                    /* every array starts at 0 */
    int first_move = 1;
    char line[50];

    while (1) {
        draw(&b, 0);
        printf("Flags: %d of %d mines. Safe squares left: %d\n",
               count_flags(&b), MINES, SIZE * SIZE - MINES - b.opened);

        int r, c;
        char f, extra;
        int flagging = 0;
        read_line("Open (row col) or flag (f row col): ", line, sizeof line);
        if (sscanf(line, " %c %d %d %c", &f, &r, &c, &extra) == 3 && (f == 'f' || f == 'F')) {
            flagging = 1;
        } else if (sscanf(line, "%d %d %c", &r, &c, &extra) != 2) {
            printf("  Type the row and the column, like 3 7, or f 3 7 for a flag.\n");
            continue;
        }
        if (r < 1 || r > SIZE || c < 1 || c > SIZE) {
            printf("  Rows and columns go from 1 to %d.\n", SIZE);
            continue;
        }
        r--;                          /* the arrays start at 0 */
        c--;

        if (flagging) {
            if (b.open[r][c]) {
                printf("  That square is already open.\n");
            } else {
                b.flag[r][c] = !b.flag[r][c];
            }
            continue;
        }
        if (b.flag[r][c]) {
            printf("  There is a flag there. Type f %d %d to take it away first.\n", r + 1, c + 1);
            continue;
        }
        if (b.open[r][c]) {
            printf("  That square is already open.\n");
            continue;
        }

        if (first_move) {
            place_mines(&b, r, c);
            first_move = 0;
        }
        if (b.mine[r][c]) {
            draw(&b, 1);
            printf("BOOM! There was a mine at row %d, column %d.\n", r + 1, c + 1);
            return 0;
        }
        int before = b.opened;
        open_square(&b, r, c);
        if (b.opened - before > 1) {
            printf("  Opened %d squares at once.\n", b.opened - before);
        }
        if (b.opened == SIZE * SIZE - MINES) {
            draw(&b, 1);
            printf("You opened every safe square. You win!\n");
            return 1;
        }
    }
}

int main(void)
{
    char line[50];
    int wins = 0, games = 0;
    unsigned int seed = 0;
    char extra;

    printf("Minesweeper: %d x %d squares, %d mines.\n", SIZE, SIZE, MINES);
    printf("# is closed, . has no mines around it, a number is how many of the\n");
    printf("8 squares around it are mines, F is a flag.\n\n");

    while (1) {
        read_line("Seed number (Enter for a new game): ", line, sizeof line);
        if (line[0] == '\0') {
            seed = (unsigned int)time(NULL);
            break;
        }
        if (sscanf(line, "%u %c", &seed, &extra) == 1 && line[0] != '-') {
            break;
        }
        printf("  Please type a whole number from 0 up, or press Enter.\n");
    }
    printf("Seed: %u\n", seed);
    srand(seed);

    while (1) {
        wins += play();
        games++;
        printf("Score: %d win%s in %d game%s.\n", wins, wins == 1 ? "" : "s",
               games, games == 1 ? "" : "s");
        read_line("\nPlay again? Type 1 for yes (Enter means no): ", line, sizeof line);
        if (strcmp(line, "1") != 0) {
            break;
        }
    }
    printf("Bye!\n");
    return 0;
}
