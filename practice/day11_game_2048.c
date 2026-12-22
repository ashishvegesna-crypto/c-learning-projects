/* Day 11: the game 2048 on a 4 x 4 board
 *
 * Every move pushes all the tiles as far as they go in one direction
 * (w = up, a = left, s = down, d = right). Two tiles with the same number
 * that bump into each other join into one tile with their sum, and the
 * sum is added to the score. After every move that changes something, a
 * new tile (2, or sometimes 4) appears on an empty square. Make a 2048
 * tile to win. The game is lost when the board is full and no two tiles
 * next to each other are the same.
 *
 * The trick is that only ONE function really moves tiles: slide_left()
 * pushes a row of 4 numbers to the left. For the other directions, the
 * program copies a row or column into a line of 4, in the order the
 * tiles move, slides that line left and copies it back:
 *
 *   right: a row read from right to left
 *   up:    a column read from top to bottom
 *   down:  a column read from bottom to top
 *
 * slide_left() works in two steps. First it packs the non-zero numbers
 * to the left (2 0 2 4 becomes 2 2 4 0). Then it walks along and joins
 * two equal neighbours, and skips past the joined tile, so each tile
 * joins at most once per move (2 2 4 0 becomes 4 4 0 0, not 8 0 0 0).
 *
 * Shows: a 2D array passed to functions, one helper reused for four
 *        directions, rand and srand with a seed, and a game loop that
 *        reads several moves from one line.
 */

#include <stdio.h>
#include <stdlib.h>   /* exit, rand, srand */
#include <string.h>   /* strchr, strcspn, strcmp */
#include <ctype.h>    /* tolower, isspace */
#include <time.h>     /* time */

#define N 4
#define GOAL 2048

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

/* Push a line of N numbers to the left and join equal neighbours once.
 * Adds the joined values to *score. Returns 1 if anything changed. */
int slide_left(int line[N], int *score)
{
    int old[N];
    int packed[N] = {0};
    int count = 0;

    for (int i = 0; i < N; i++) {
        old[i] = line[i];
        if (line[i] != 0) {
            packed[count++] = line[i];
        }
    }

    int out = 0;
    for (int i = 0; i < count; i++) {
        if (i + 1 < count && packed[i] == packed[i + 1]) {
            line[out++] = packed[i] * 2;
            *score += packed[i] * 2;
            i++;                  /* the second tile is used up */
        } else {
            line[out++] = packed[i];
        }
    }
    while (out < N) {
        line[out++] = 0;
    }

    for (int i = 0; i < N; i++) {
        if (line[i] != old[i]) {
            return 1;
        }
    }
    return 0;
}

/* The row and column of square k (0 to N-1) of line i, for a direction.
 * Square 0 is the one the tiles move towards. */
void square_of(char dir, int i, int k, int *r, int *c)
{
    switch (dir) {
    case 'a': *r = i;         *c = k;         break;   /* left  */
    case 'd': *r = i;         *c = N - 1 - k; break;   /* right */
    case 'w': *r = k;         *c = i;         break;   /* up    */
    default:  *r = N - 1 - k; *c = i;         break;   /* down  */
    }
}

/* Make one move. Returns 1 if any tile moved or joined. */
int move(int board[N][N], char dir, int *score)
{
    int changed = 0;
    for (int i = 0; i < N; i++) {
        int line[N];
        int r, c;
        for (int k = 0; k < N; k++) {
            square_of(dir, i, k, &r, &c);
            line[k] = board[r][c];
        }
        if (slide_left(line, score)) {
            changed = 1;
        }
        for (int k = 0; k < N; k++) {
            square_of(dir, i, k, &r, &c);
            board[r][c] = line[k];
        }
    }
    return changed;
}

/* Put a 2 (9 times in 10) or a 4 on a random empty square. */
void add_tile(int board[N][N])
{
    int empty[N * N];
    int count = 0;
    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            if (board[r][c] == 0) {
                empty[count++] = r * N + c;
            }
        }
    }
    if (count == 0) {
        return;
    }
    int pick = empty[rand() % count];
    board[pick / N][pick % N] = (rand() % 10 == 0) ? 4 : 2;
}

/* 1 if some move is still possible: an empty square or two equal
 * neighbours side by side or one above the other. */
int can_move(int board[N][N])
{
    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            if (board[r][c] == 0) {
                return 1;
            }
            if (c + 1 < N && board[r][c] == board[r][c + 1]) {
                return 1;
            }
            if (r + 1 < N && board[r][c] == board[r + 1][c]) {
                return 1;
            }
        }
    }
    return 0;
}

int biggest(int board[N][N])
{
    int best = 0;
    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            if (board[r][c] > best) {
                best = board[r][c];
            }
        }
    }
    return best;
}

void show(int board[N][N], int score, int moves)
{
    printf("\n  Score: %d   Moves: %d\n", score, moves);
    printf("  +------+------+------+------+\n");
    for (int r = 0; r < N; r++) {
        printf("  |");
        for (int c = 0; c < N; c++) {
            if (board[r][c] == 0) {
                printf("   .  |");
            } else {
                printf(" %4d |", board[r][c]);
            }
        }
        printf("\n  +------+------+------+------+\n");
    }
}

/* A few lines checked by hand, so a mistake in slide_left() shows up
 * before the game starts. */
int check_slide(void)
{
    struct {
        int in[N], out[N], points;
    } tests[] = {
        {{2, 0, 2, 4}, {4, 4, 0, 0}, 4},     /* join once, not 8 */
        {{2, 2, 2, 2}, {4, 4, 0, 0}, 8},
        {{4, 4, 8, 8}, {8, 16, 0, 0}, 24},
        {{2, 2, 2, 0}, {4, 2, 0, 0}, 4},     /* the left pair joins first */
        {{0, 0, 0, 2}, {2, 0, 0, 0}, 0},
        {{2, 4, 8, 16}, {2, 4, 8, 16}, 0},   /* nothing moves */
    };
    int count = (int)(sizeof tests / sizeof tests[0]);
    int failed = 0;
    for (int t = 0; t < count; t++) {
        int line[N];
        int points = 0;
        for (int k = 0; k < N; k++) {
            line[k] = tests[t].in[k];
        }
        slide_left(line, &points);
        for (int k = 0; k < N; k++) {
            if (line[k] != tests[t].out[k]) {
                failed++;
                break;
            }
        }
        if (points != tests[t].points) {
            failed++;
        }
    }
    return failed;
}

/* Play one game. Returns the score. */
int play(int *best_tile)
{
    int board[N][N] = {{0}};
    int score = 0, moves = 0;
    int won = 0;              /* 1 once the player has made GOAL */
    char line[100];

    add_tile(board);
    add_tile(board);

    while (1) {
        show(board, score, moves);
        if (!can_move(board)) {
            printf("\nNo moves left. Game over.\n");
            break;
        }
        read_line("Move with w a s d (several at once is fine, q to stop): ",
                  line, sizeof line);

        int quit = 0;
        for (int i = 0; line[i] != '\0' && !quit; i++) {
            char ch = (char)tolower((unsigned char)line[i]);
            if (isspace((unsigned char)ch)) {
                continue;
            }
            if (ch == 'q') {
                quit = 1;
            } else if (ch == 'w' || ch == 'a' || ch == 's' || ch == 'd') {
                if (move(board, ch, &score)) {
                    add_tile(board);
                    moves++;
                } else {
                    printf("  Nothing moves with %c.\n", ch);
                }
                if (!won && biggest(board) >= GOAL) {
                    won = 1;
                    show(board, score, moves);
                    printf("\nYou made %d! You win.\n", GOAL);
                    read_line("Keep playing? Type 1 for yes (Enter means no): ", line, sizeof line);
                    if (strcmp(line, "1") != 0) {
                        quit = 1;
                    }
                    break;    /* line now holds the answer, not moves */
                }
                if (!can_move(board)) {
                    break;
                }
            } else {
                printf("  '%c' is not a move. Use w, a, s, d or q.\n", line[i]);
                break;        /* skip the rest of the line */
            }
        }
        if (quit) {
            show(board, score, moves);
            break;
        }
    }

    int top = biggest(board);
    printf("Biggest tile: %d. Final score: %d in %d moves.\n", top, score, moves);
    if (top > *best_tile) {
        *best_tile = top;
    }
    return score;
}

int main(void)
{
    char line[50];
    unsigned int seed = 0;
    char extra;

    if (check_slide() != 0) {
        printf("slide_left() is wrong in %d checks. Fix it first.\n", check_slide());
        return 1;
    }

    printf("2048: join equal tiles to make %d.\n", GOAL);
    printf("w = up, a = left, s = down, d = right. Equal tiles that meet join into one.\n\n");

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

    int best_score = 0, best_tile = 0, games = 0;
    while (1) {
        int score = play(&best_tile);
        games++;
        if (score > best_score) {
            best_score = score;
        }
        printf("Best so far: score %d, tile %d (%d game%s).\n",
               best_score, best_tile, games, games == 1 ? "" : "s");
        read_line("\nPlay again? Type 1 for yes (Enter means no): ", line, sizeof line);
        if (strcmp(line, "1") != 0) {
            break;
        }
    }
    printf("Bye!\n");
    return 0;
}
