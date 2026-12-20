/* Day 9: Connect Four for two players or against the computer
 *
 * The board stands up: 6 rows and 7 columns. A piece dropped into a
 * column falls to the lowest empty square. Four in a row across, up and
 * down, or on either slant wins.
 *
 * Checking for a win does not need a table of every line like
 * day05_tic_tac_toe.c (there are 69 of them here). Only the piece just
 * dropped can make a new line, so from that square we count matching
 * pieces in both directions along each of the 4 lines through it.
 *
 * The computer plays simply: win if it can, block if you are about to
 * win, never drop a piece that lets you win straight after, and
 * otherwise prefer the middle columns.
 *
 * Shows: a 2D array with gravity, direction steps in two small arrays,
 *        trying a move and taking it back, and rand / srand with a seed.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit, rand, srand */
#include <string.h>   /* strchr, strcspn */
#include <time.h>     /* time */

#define ROWS 6
#define COLS 7
#define EMPTY '.'

typedef struct {
    char cell[ROWS][COLS];   /* row 0 is the top */
    int moves;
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

void clear_board(Board *b)
{
    for (int r = 0; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            b->cell[r][c] = EMPTY;
        }
    }
    b->moves = 0;
}

void draw_board(const Board *b)
{
    printf("\n");
    for (int r = 0; r < ROWS; r++) {
        printf("  |");
        for (int c = 0; c < COLS; c++) {
            printf(" %c", b->cell[r][c]);
        }
        printf(" |\n");
    }
    printf("  +---------------+\n   ");
    for (int c = 1; c <= COLS; c++) {
        printf(" %d", c);
    }
    printf("\n");
}

/* Drop a piece into column c. Returns the row it lands in, or -1 if the
 * column is full. */
int drop(Board *b, int c, char piece)
{
    for (int r = ROWS - 1; r >= 0; r--) {      /* look from the bottom up */
        if (b->cell[r][c] == EMPTY) {
            b->cell[r][c] = piece;
            b->moves++;
            return r;
        }
    }
    return -1;
}

/* Take the top piece out of column c again (used when trying moves). */
void undrop(Board *b, int c)
{
    for (int r = 0; r < ROWS; r++) {
        if (b->cell[r][c] != EMPTY) {
            b->cell[r][c] = EMPTY;
            b->moves--;
            return;
        }
    }
}

/* How many of the same piece in a row from (r, c), stepping by (dr, dc),
 * not counting (r, c) itself. */
int count_way(const Board *b, int r, int c, int dr, int dc)
{
    char piece = b->cell[r][c];
    int count = 0;
    r += dr;
    c += dc;
    while (r >= 0 && r < ROWS && c >= 0 && c < COLS && b->cell[r][c] == piece) {
        count++;
        r += dr;
        c += dc;
    }
    return count;
}

/* 1 if the piece at (r, c) is part of four (or more) in a row. */
int makes_four(const Board *b, int r, int c)
{
    /* The 4 lines through a square: across, up and down, and both slants. */
    const int dr[4] = {0, 1, 1, 1};
    const int dc[4] = {1, 0, 1, -1};
    for (int k = 0; k < 4; k++) {
        int line = 1 + count_way(b, r, c, dr[k], dc[k]) + count_way(b, r, c, -dr[k], -dc[k]);
        if (line >= 4) {
            return 1;
        }
    }
    return 0;
}

/* 1 if dropping piece into column c would win at once. */
int wins_at(Board *b, int c, char piece)
{
    int r = drop(b, c, piece);
    if (r < 0) {
        return 0;
    }
    int win = makes_four(b, r, c);
    undrop(b, c);
    return win;
}

int computer_move(Board *b, char me, char you)
{
    /* 1. Win if we can. */
    for (int c = 0; c < COLS; c++) {
        if (wins_at(b, c, me)) {
            return c;
        }
    }
    /* 2. Block a column where you would win. */
    for (int c = 0; c < COLS; c++) {
        if (wins_at(b, c, you)) {
            return c;
        }
    }
    /* 3. Score the other columns: the middle is worth more, because more
     *    lines of four pass through it, and a column that lets you win on
     *    top of our piece is worth nothing. */
    const int worth[COLS] = {1, 2, 3, 4, 3, 2, 1};
    int best[COLS], best_count = 0, best_score = -1;
    for (int c = 0; c < COLS; c++) {
        if (drop(b, c, me) < 0) {
            continue;                              /* full */
        }
        int score = worth[c] * 10 + rand() % 10;   /* a little luck so games differ */
        if (wins_at(b, c, you)) {
            score = 0;
        }
        undrop(b, c);
        if (score > best_score) {
            best_score = score;
            best_count = 0;
        }
        if (score == best_score) {
            best[best_count++] = c;
        }
    }
    return best[rand() % best_count];
}

/* Play one game. Returns the winner's piece, or EMPTY for a draw. */
char play(int against_computer)
{
    Board b;
    char line[50];
    char players[2] = {'X', 'O'};
    int turn = 0;

    clear_board(&b);
    while (1) {
        draw_board(&b);
        char piece = players[turn];
        int c;
        if (against_computer && piece == 'O') {
            c = computer_move(&b, 'O', 'X');
            printf("The computer drops O into column %d.\n", c + 1);
        } else {
            while (1) {
                char question[60];
                char extra;
                snprintf(question, sizeof question, "Player %c, column (1 to %d): ", piece, COLS);
                read_line(question, line, sizeof line);
                if (sscanf(line, "%d %c", &c, &extra) != 1 || c < 1 || c > COLS) {
                    printf("  Please type a column number from 1 to %d.\n", COLS);
                    continue;
                }
                c--;                               /* columns are 1 to 7 on screen, 0 to 6 inside */
                if (b.cell[0][c] != EMPTY) {
                    printf("  Column %d is full. Pick another.\n", c + 1);
                    continue;
                }
                break;
            }
        }

        int r = drop(&b, c, piece);
        if (makes_four(&b, r, c)) {
            draw_board(&b);
            return piece;
        }
        if (b.moves == ROWS * COLS) {
            draw_board(&b);
            return EMPTY;
        }
        turn = 1 - turn;
    }
}

int main(void)
{
    int score_x = 0, score_o = 0, draws = 0;

    printf("Connect Four: drop pieces and get four in a row.\n");
    int mode = ask_whole("1. Two players\n2. Against the computer\nChoose (Enter means 2): ",
                         1, 2, 2);
    if (mode == 2) {
        int seed = ask_whole("Seed number for the computer (Enter for a new game each time): ",
                             0, 1000000, -1);
        if (seed < 0) {
            seed = (int)(time(NULL) % 1000000);
        }
        printf("Seed: %d. You are X and go first.\n", seed);
        srand((unsigned int)seed);
    }

    while (1) {
        char winner = play(mode == 2);
        if (winner == EMPTY) {
            printf("The board is full: a draw.\n");
            draws++;
        } else {
            if (mode == 2) {
                printf(winner == 'X' ? "You win!\n" : "The computer wins.\n");
            } else {
                printf("Player %c wins!\n", winner);
            }
            if (winner == 'X') {
                score_x++;
            } else {
                score_o++;
            }
        }
        printf("Score: X %d, O %d, draws %d\n", score_x, score_o, draws);
        if (ask_whole("Play again? (1 = yes, Enter = no): ", 0, 1, 0) != 1) {
            break;
        }
    }
    printf("Bye!\n");
    return 0;
}
