/* Day 13: Lights Out, with the whole board kept in one number
 *
 * The board is 5 x 5 lights. Pressing a light switches it and its
 * neighbours above, below, left and right (not round the edges). The
 * aim is to switch every light off.
 *
 * The 25 lights are the 25 lowest bits of one uint32_t: the light in
 * row r, column c is bit r * 5 + c. Pressing a light is then a single
 * XOR with a mask that has the light and its neighbours set, and the
 * 25 masks are worked out once at the start. "All off" is board == 0.
 *
 * Solving by "chasing the lights": once the top row of presses is
 * chosen, the rest is forced. Any light still on in row 1 can only be
 * switched off by pressing the light under it in row 2, and so on down
 * to the bottom. So the program tries all 2^5 = 32 ways to press the
 * top row, chases every light down, and keeps the ways that leave the
 * bottom row dark. Of those it shows the one with the fewest presses.
 *
 * Pressing the same light twice does nothing, and the order of presses
 * does not matter (XOR is like that), so a solution is just a set of
 * lights, which is again a 25-bit number.
 *
 * Choice 3 uses the same chasing on an empty board to find the sets of
 * presses that change nothing at all. There are 4 of them, so every
 * board that can be solved has 4 solutions, and only one board in 4
 * (2^23 of the 2^25) can be solved. A board you type is checked first.
 *
 * Shows: bit masks with <<, ^, & and |, uint32_t from <stdint.h>,
 *        counting bits, trying every case of a small number, rand and
 *        srand with a seed, and reading moves such as "2 4".
 */

#include <stdio.h>
#include <stdlib.h>   /* rand, srand, exit */
#include <string.h>   /* strchr, strcspn, strcmp, strlen */
#include <stdint.h>   /* uint32_t */
#include <time.h>     /* time */

#define SIZE 5
#define CELLS (SIZE * SIZE)

static uint32_t press_mask[CELLS];

uint32_t bit(int r, int c)
{
    return (uint32_t)1 << (r * SIZE + c);
}

void make_masks(void)
{
    for (int r = 0; r < SIZE; r++) {
        for (int c = 0; c < SIZE; c++) {
            uint32_t m = bit(r, c);
            if (r > 0)        m |= bit(r - 1, c);
            if (r < SIZE - 1) m |= bit(r + 1, c);
            if (c > 0)        m |= bit(r, c - 1);
            if (c < SIZE - 1) m |= bit(r, c + 1);
            press_mask[r * SIZE + c] = m;
        }
    }
}

int count_bits(uint32_t x)
{
    int n = 0;
    while (x != 0) {
        x &= x - 1;
        n++;
    }
    return n;
}

/* Apply every press in the set. */
uint32_t press_all(uint32_t board, uint32_t presses)
{
    for (int i = 0; i < CELLS; i++) {
        if (presses & ((uint32_t)1 << i)) {
            board ^= press_mask[i];
        }
    }
    return board;
}

/* Press the top row as in first_row (5 bits), then chase the lights
 * down. Puts the presses used in *presses and returns what is left on
 * (only the bottom row can still have lights on). */
uint32_t chase(uint32_t board, uint32_t first_row, uint32_t *presses)
{
    uint32_t used = first_row;
    board = press_all(board, first_row);
    for (int r = 0; r < SIZE - 1; r++) {
        for (int c = 0; c < SIZE; c++) {
            if (board & bit(r, c)) {
                board ^= press_mask[(r + 1) * SIZE + c];
                used |= bit(r + 1, c);
            }
        }
    }
    *presses = used;
    return board;
}

/* Returns the number of solutions (0 or 4) and puts the shortest in *best. */
int solve(uint32_t board, uint32_t *best)
{
    int found = 0;
    for (uint32_t first = 0; first < (1u << SIZE); first++) {
        uint32_t presses;
        if (chase(board, first, &presses) == 0) {
            if (found == 0 || count_bits(presses) < count_bits(*best)) {
                *best = presses;
            }
            found++;
        }
    }
    return found;
}

/* '#' is on and '.' is off; with marks, a light to press shows as 'X'
 * (on) or 'x' (off). */
void print_board(uint32_t board, uint32_t marks)
{
    printf("\n     1 2 3 4 5\n");
    for (int r = 0; r < SIZE; r++) {
        printf("  %d  ", r + 1);
        for (int c = 0; c < SIZE; c++) {
            int on = (board & bit(r, c)) != 0;
            char ch = on ? '#' : '.';
            if (marks & bit(r, c)) {
                ch = on ? 'X' : 'x';
            }
            printf("%c ", ch);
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

/* ---------- playing ---------- */

void play(uint32_t board)
{
    uint32_t start = board;
    int moves = 0;
    uint32_t best;
    solve(board, &best);
    printf("This board can be solved in %d presses.\n", count_bits(best));
    printf("Press a light with its row and column, such as 2 4.\n");
    printf("h = hint, s = show a solution, r = start again, q = give up.\n");

    while (1) {
        print_board(board, 0);
        if (board == 0) {
            printf("\nAll the lights are off, in %d press%s (the fewest possible was %d).\n",
                   moves, moves == 1 ? "" : "es", count_bits(best));
            return;
        }
        char line[100];
        read_line("Press: ", line, sizeof line);
        int r, c;
        char extra;
        uint32_t now;
        if (strcmp(line, "q") == 0) {
            return;
        } else if (strcmp(line, "r") == 0) {
            board = start;
            moves = 0;
        } else if (strcmp(line, "h") == 0 || strcmp(line, "s") == 0) {
            solve(board, &now);
            if (line[0] == 's') {
                printf("Press the lights marked X or x (%d of them):", count_bits(now));
                print_board(board, now);
            } else {
                for (int i = 0; i < CELLS; i++) {        /* the first one */
                    if (now & ((uint32_t)1 << i)) {
                        printf("Try %d %d (%d press%s to go).\n", i / SIZE + 1, i % SIZE + 1,
                               count_bits(now), count_bits(now) == 1 ? "" : "es");
                        break;
                    }
                }
            }
        } else if (sscanf(line, "%d %d %c", &r, &c, &extra) == 2 &&
                   r >= 1 && r <= SIZE && c >= 1 && c <= SIZE) {
            board ^= press_mask[(r - 1) * SIZE + (c - 1)];
            moves++;
        } else {
            printf("  Type a row and a column from 1 to 5 (such as 2 4), or h, s, r or q.\n");
        }
    }
}

void new_game(void)
{
    char line[100];
    unsigned seed;
    read_line("\nSeed number (Enter for a new game every time): ", line, sizeof line);
    char extra;
    long typed;
    if (line[0] != '\0' && sscanf(line, "%ld %c", &typed, &extra) == 1 && typed >= 0) {
        seed = (unsigned)typed;
    } else {
        if (line[0] != '\0') {
            printf("  That is not a seed number, so a new one is used.\n");
        }
        seed = (unsigned)time(NULL) % 100000;
    }
    srand(seed);
    int presses = ask_whole("How many random presses to make it (1 to 25, Enter for 8): ",
                            1, CELLS, 8);

    /* Starting from all off and pressing at random always gives a board
     * that can be solved. Different lights each time, so none cancel. */
    uint32_t chosen = 0;
    while (count_bits(chosen) < presses) {
        chosen |= (uint32_t)1 << (rand() % CELLS);
    }
    uint32_t board = press_all(0, chosen);
    printf("\nGame with seed %u and %d presses.\n", seed, presses);
    play(board);
}

void typed_board(void)
{
    uint32_t board = 0;
    printf("\nType 5 rows of 5 characters, # for on and . for off\n");
    printf("(Enter on the first row for an example that cannot be solved):\n");
    for (int r = 0; r < SIZE; r++) {
        char line[100], question[20];
        snprintf(question, sizeof question, "  Row %d: ", r + 1);
        while (1) {
            read_line(question, line, sizeof line);
            if (r == 0 && line[0] == '\0') {
                board = bit(0, 0);          /* one light in a corner */
                r = SIZE;
                break;
            }
            int ok = (int)strlen(line) == SIZE;
            for (int c = 0; ok && c < SIZE; c++) {
                if (line[c] != '#' && line[c] != '.') {
                    ok = 0;
                }
            }
            if (ok) {
                for (int c = 0; c < SIZE; c++) {
                    if (line[c] == '#') {
                        board |= bit(r, c);
                    }
                }
                break;
            }
            printf("  Please type exactly 5 characters, each # or . (such as #..#.).\n");
        }
    }
    print_board(board, 0);
    uint32_t best;
    if (board == 0) {
        printf("\nEvery light is already off.\n");
    } else if (solve(board, &best) == 0) {
        uint32_t presses;
        uint32_t left = chase(board, 0, &presses);
        printf("\nThis board cannot be solved: whatever the top row, chasing the lights\n");
        printf("down always leaves some on in the bottom row (with no top row presses,\n");
        printf("%d stay on).\n", count_bits(left));
    } else {
        printf("\nIt can be solved in %d presses. Let's play it.\n", count_bits(best));
        play(board);
    }
}

void quiet_patterns(void)
{
    printf("\nPresses that change nothing: chase an EMPTY board for each top row.\n");
    int count = 0;
    for (uint32_t first = 0; first < (1u << SIZE); first++) {
        uint32_t presses;
        if (chase(0, first, &presses) == 0) {
            count++;
            if (presses != 0) {
                printf("\n%d presses (marked x) that leave the board as it was:", count_bits(presses));
                print_board(0, presses);
                if (press_all(0, presses) != 0) {
                    printf("  Check FAILED: they did change the board.\n");
                }
            }
        }
    }
    printf("\nThere are %d such sets (counting pressing nothing at all).\n", count);
    printf("Adding one to a solution gives another solution, so a board that can be\n");
    printf("solved has %d solutions, and only 2^25 / %d = %d of the %d boards can be solved.\n",
           count, count, (1 << CELLS) / count, 1 << CELLS);

    /* check: random solvable boards must always be solved */
    srand(1);
    int ok = 0;
    for (int t = 0; t < 10000; t++) {
        /* two rand() calls, as RAND_MAX can be as small as 32767 */
        uint32_t presses = (((uint32_t)rand() << 15) ^ (uint32_t)rand()) & ((1u << CELLS) - 1);
        uint32_t board = press_all(0, presses);
        uint32_t best;
        if (solve(board, &best) == count && press_all(board, best) == 0) {
            ok++;
        }
    }
    printf("Check: %d of 10000 random boards made by pressing were solved, each with %d solutions.\n",
           ok, count);
}

int main(void)
{
    make_masks();
    printf("Lights Out on a 5 x 5 board\n");
    char line[100];
    while (1) {
        printf("\n1. New game\n");
        printf("2. Type a board and solve it\n");
        printf("3. Why only one board in 4 can be solved\n");
        printf("4. Quit\n");
        read_line("Choice (Enter for 1): ", line, sizeof line);
        if (line[0] == '\0' || strcmp(line, "1") == 0) {
            new_game();
        } else if (strcmp(line, "2") == 0) {
            typed_board();
        } else if (strcmp(line, "3") == 0) {
            quiet_patterns();
        } else if (strcmp(line, "4") == 0 || strcmp(line, "q") == 0) {
            printf("Bye.\n");
            return 0;
        } else {
            printf("  Please type 1, 2, 3 or 4.\n");
        }
    }
}
